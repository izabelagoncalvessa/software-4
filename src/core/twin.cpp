#include "opentwinpcb.hpp"

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <numeric>
#include <sstream>

namespace otpcb {

namespace {
std::string escape_json(const std::string& value) {
    std::ostringstream oss;
    for (char c : value) {
        switch (c) {
        case '\\': oss << "\\\\"; break;
        case '"': oss << "\\\""; break;
        case '\n': oss << "\\n"; break;
        default: oss << c; break;
        }
    }
    return oss.str();
}

double mask_coverage(const cv::Mat& mask) {
    if (mask.empty()) return 0.0;
    double sumVal = cv::sum(mask > 0)[0];
    double total = mask.total();
    return total > 0 ? sumVal / total : 0.0;
}

void copy_if_exists(const std::filesystem::path& src, const std::filesystem::path& dst) {
    std::error_code ec;
    if (!std::filesystem::exists(src)) return;
    ensure_directory(dst.parent_path());
    std::filesystem::copy_file(src, dst, std::filesystem::copy_options::overwrite_existing, ec);
}
}

void run_twin(PipelineContext& ctx) {
    discover_layers(ctx);
    std::vector<std::string> vectorLines;
    if (std::filesystem::exists(ctx.data_work / "vector_meta.csv")) {
        std::ifstream ifs(ctx.data_work / "vector_meta.csv");
        std::string line;
        while (std::getline(ifs, line)) {
            if (!line.empty()) vectorLines.push_back(line);
        }
    }
    std::vector<std::string> viaLines;
    if (std::filesystem::exists(ctx.data_work / "vias.csv")) {
        std::ifstream ifs(ctx.data_work / "vias.csv");
        std::string line;
        while (std::getline(ifs, line)) {
            if (!line.empty()) viaLines.push_back(line);
        }
    }
    int netsCount = 0;
    auto netPath = ctx.out_nets / "otpcb.net";
    if (std::filesystem::exists(netPath)) {
        std::ifstream ifs(netPath);
        std::string line;
        while (std::getline(ifs, line)) {
            if (line.find("(net (code") != std::string::npos) {
                ++netsCount;
            }
        }
    }

    double coverageSum = 0.0;
    int coverageCount = 0;
    for (const auto& layer : ctx.layers) {
        cv::Mat mask = cv::imread(layer.mask_path.string(), cv::IMREAD_GRAYSCALE);
        if (!mask.empty()) {
            coverageSum += mask_coverage(mask);
            ++coverageCount;
        }
    }
    double avgCoverage = coverageCount > 0 ? coverageSum / coverageCount : 0.0;

    std::ostringstream json;
    json << "{\n";
    json << "  \"generated\": \"" << timestamp() << "\",\n";
    json << "  \"layers\": " << ctx.layers.size() << ",\n";
    json << "  \"tracks\": " << (vectorLines.size() > 0 ? static_cast<int>(vectorLines.size() - 1) : 0) << ",\n";
    json << "  \"vias\": " << (viaLines.size() > 0 ? static_cast<int>(viaLines.size() - 1) : 0) << ",\n";
    json << "  \"nets\": " << netsCount << ",\n";
    json << "  \"metrics\": {\n";
    json << "    \"average_mask_coverage\": " << avgCoverage << "\n";
    json << "  },\n";
    json << "  \"artifacts\": {\n";
    for (size_t i = 0; i < ctx.layers.size(); ++i) {
        const auto& layer = ctx.layers[i];
        json << "    \"" << escape_json(layer.name) << "\": {\n";
        json << "      \"prepared\": \"" << escape_json(layer.prepared_image.string()) << "\",\n";
        json << "      \"mask\": \"" << escape_json(layer.mask_path.string()) << "\"\n";
        json << "    }";
        if (i + 1 != ctx.layers.size()) json << ",";
        json << "\n";
    }
    json << "  }\n";
    json << "}\n";

    auto twinJsonPath = ctx.out_twin / "twin.json";
    write_text_file(twinJsonPath, json.str());

    auto bundleRoot = ctx.out_twin / "bundle";
    ensure_directory(bundleRoot);
    ensure_directory(bundleRoot / "images");
    ensure_directory(bundleRoot / "vectors");
    ensure_directory(bundleRoot / "nets");
    ensure_directory(bundleRoot / "reports");

    for (const auto& layer : ctx.layers) {
        copy_if_exists(layer.prepared_image, bundleRoot / "images" / layer.prepared_image.filename());
        copy_if_exists(layer.mask_path, bundleRoot / "images" / layer.mask_path.filename());
        copy_if_exists(layer.svg_path, bundleRoot / "vectors" / layer.svg_path.filename());
        copy_if_exists(layer.dxf_path, bundleRoot / "cad" / layer.dxf_path.filename());
    }
    copy_if_exists(ctx.out_vectors / "index.json", bundleRoot / "reports" / "vectors_index.json");
    copy_if_exists(ctx.data_out / "vias.json", bundleRoot / "reports" / "vias.json");
    copy_if_exists(ctx.out_nets / "otpcb.net", bundleRoot / "nets" / "otpcb.net");
    copy_if_exists(ctx.out_nets / "skidl.py", bundleRoot / "nets" / "skidl.py");
    copy_if_exists(twinJsonPath, bundleRoot / "reports" / "twin.json");

    auto packagePath = ctx.out_twin / "MyBoard.otptwin";
    auto ps = powershell_path();
    std::ostringstream cmd;
    std::string bundleGlob = (bundleRoot / "*").string();
    for (auto& ch : bundleGlob) {
        if (ch == '\\') ch = '/';
    }
    std::string packageStr = packagePath.string();
    for (auto& ch : packageStr) {
        if (ch == '\\') ch = '/';
    }
    cmd << "\"" << ps.string() << "\" -NoProfile -Command \"Compress-Archive -Path '" << bundleGlob << "' -DestinationPath '" << packageStr << "' -Force\"";
    int result = std::system(cmd.str().c_str());
    if (result != 0) {
        ctx.log("Failed to create .otptwin via Compress-Archive, writing placeholder");
        write_text_file(packagePath, "OpenTwinPCB bundle creation failed: see logs.");
    }
}

} // namespace otpcb