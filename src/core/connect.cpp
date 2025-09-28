#include "opentwinpcb.hpp"

#include <opencv2/core.hpp>

#include <sstream>
#include <unordered_map>

namespace otpcb {

namespace {
struct Node {
    std::string id;
    std::string layer;
    cv::Rect bbox;
};

struct Via {
    std::string id;
    cv::Point2d center;
    double diameter{0.0};
    std::vector<std::string> layers;
};

struct DisjointSet {
    std::vector<int> parent;
    int find(int x) {
        if (parent[x] == x) return x;
        parent[x] = find(parent[x]);
        return parent[x];
    }
    void unite(int a, int b) {
        int ra = find(a);
        int rb = find(b);
        if (ra != rb) parent[rb] = ra;
    }
};

std::vector<Node> load_nodes(const std::filesystem::path& csvPath) {
    std::vector<Node> nodes;
    if (!std::filesystem::exists(csvPath)) return nodes;
    std::ifstream ifs(csvPath);
    std::string line;
    std::getline(ifs, line);
    while (std::getline(ifs, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        Node node;
        std::string token;
        std::getline(ss, node.id, ',');
        std::getline(ss, node.layer, ',');
        std::getline(ss, token, ',');
        int x = std::stoi(token);
        std::getline(ss, token, ',');
        int y = std::stoi(token);
        std::getline(ss, token, ',');
        int w = std::stoi(token);
        std::getline(ss, token, ',');
        int h = std::stoi(token);
        node.bbox = cv::Rect(x, y, w, h);
        nodes.push_back(node);
    }
    return nodes;
}

std::vector<Via> load_vias(const std::filesystem::path& csvPath) {
    std::vector<Via> vias;
    if (!std::filesystem::exists(csvPath)) return vias;
    std::ifstream ifs(csvPath);
    std::string line;
    std::getline(ifs, line);
    while (std::getline(ifs, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        Via via;
        std::string token;
        std::getline(ss, via.id, ',');
        std::getline(ss, token, ',');
        via.center.x = std::stod(token);
        std::getline(ss, token, ',');
        via.center.y = std::stod(token);
        std::getline(ss, token, ',');
        via.diameter = std::stod(token);
        std::getline(ss, token, ',');
        if (!token.empty()) via.layers.push_back(token);
        vias.push_back(via);
    }
    return vias;
}

bool overlaps(const cv::Rect& a, const cv::Rect& b) {
    return (a & b).area() > 0;
}

bool touches_via(const Node& node, const Via& via) {
    cv::Rect expanded = node.bbox;
    expanded.x -= static_cast<int>(via.diameter / 2);
    expanded.y -= static_cast<int>(via.diameter / 2);
    expanded.width += static_cast<int>(via.diameter);
    expanded.height += static_cast<int>(via.diameter);
    return expanded.contains(via.center);
}
}

void run_connect(PipelineContext& ctx) {
    ctx.log("Building connectivity graph");
    auto nodes = load_nodes(ctx.data_work / "vector_meta.csv");
    auto vias = load_vias(ctx.data_work / "vias.csv");
    int total = static_cast<int>(nodes.size() + vias.size());
    DisjointSet dsu;
    dsu.parent.resize(total);
    for (int i = 0; i < total; ++i) dsu.parent[i] = i;

    for (size_t i = 0; i < nodes.size(); ++i) {
        for (size_t j = i + 1; j < nodes.size(); ++j) {
            if (nodes[i].layer == nodes[j].layer && overlaps(nodes[i].bbox, nodes[j].bbox)) {
                dsu.unite(static_cast<int>(i), static_cast<int>(j));
            }
        }
    }

    for (size_t v = 0; v < vias.size(); ++v) {
        size_t viaIndex = nodes.size() + v;
        for (size_t n = 0; n < nodes.size(); ++n) {
            if (touches_via(nodes[n], vias[v])) {
                dsu.unite(static_cast<int>(viaIndex), static_cast<int>(n));
            }
        }
    }

    std::unordered_map<int, std::vector<std::string>> netMembers;
    for (size_t i = 0; i < nodes.size(); ++i) {
        int root = dsu.find(static_cast<int>(i));
        netMembers[root].push_back(nodes[i].id);
    }
    for (size_t v = 0; v < vias.size(); ++v) {
        int root = dsu.find(static_cast<int>(nodes.size() + v));
        netMembers[root].push_back(vias[v].id);
    }

    std::ostringstream netlist;
    netlist << "(export (version D)\n  (components)\n  (nets\n";
    int netCode = 1;
    std::ostringstream skidl;
    skidl << "# Auto-generated SKiDL nets\nfrom skidl import Net\n\n";
    for (const auto& entry : netMembers) {
        if (entry.second.empty()) continue;
        std::string netName = "NET" + std::to_string(netCode);
        netlist << "    (net (code " << netCode << ") (name \"" << netName << "\")\n";
        skidl << netName << " = Net('" << netName << "')\n";
        for (const auto& member : entry.second) {
            netlist << "      (node (ref " << member << ") (pin 1))\n";
            skidl << netName << ".add('\"" << member << "\"')\n";
        }
        netlist << "    )\n";
        skidl << "\n";
        ++netCode;
    }
    netlist << "  )\n)\n";
    write_text_file(ctx.out_nets / "otpcb.net", netlist.str());
    write_text_file(ctx.out_nets / "skidl.py", skidl.str());
}

} // namespace otpcb