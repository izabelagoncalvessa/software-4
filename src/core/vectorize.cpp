#include "opentwinpcb.hpp"

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <cmath>
#include <sstream>

namespace otpcb {

namespace {
struct VectorMeta {
    std::string track_id;
    std::string layer;
    cv::Rect bbox;
    double perimeter{0.0};
    double area{0.0};
};

std::string rect_to_string(const cv::Rect& r) {
    std::ostringstream oss;
    oss << "[" << r.x << ", " << r.y << ", " << r.width << ", " << r.height << "]";
    return oss.str();
}

void write_svg(const std::filesystem::path& path, const cv::Size& size, const std::vector<std::vector<cv::Point>>& contours) {
    std::ostringstream svg;
    svg << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    svg << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << size.width << "\" height=\"" << size.height << "\" viewBox=\"0 0 " << size.width << " " << size.height << "\">\n";
    svg << "  <g fill=\"none\" stroke=\"#ff8800\" stroke-width=\"1\">\n";
    for (const auto& contour : contours) {
        if (contour.empty()) continue;
        svg << "    <path d=\"M";
        for (size_t i = 0; i < contour.size(); ++i) {
            svg << contour[i].x << " " << contour[i].y;
            if (i + 1 < contour.size()) {
                svg << " L";
            }
        }
        svg << "Z\"/>\n";
    }
    svg << "  </g>\n</svg>\n";
    write_text_file(path, svg.str());
}

void write_dxf(const std::filesystem::path& path, const std::vector<std::vector<cv::Point>>& contours) {
    std::ostringstream dxf;
    dxf << "0\nSECTION\n2\nENTITIES\n";
    for (const auto& contour : contours) {
        if (contour.size() < 2) continue;
        dxf << "0\nLWPOLYLINE\n8\nCOPPER\n90\n" << contour.size() << "\n";
        for (const auto& pt : contour) {
            dxf << "10\n" << pt.x << "\n20\n" << pt.y << "\n";
        }
        dxf << "70\n1\n";
    }
    dxf << "0\nENDSEC\n0\nEOF\n";
    write_text_file(path, dxf.str());
}

void append_meta_csv(const std::filesystem::path& path, const std::vector<VectorMeta>& entries) {
    std::ostringstream csv;
    if (!std::filesystem::exists(path)) {
        csv << "track_id,layer,x,y,width,height,perimeter,area\n";
    }
    for (const auto& meta : entries) {
        csv << meta.track_id << "," << meta.layer << "," << meta.bbox.x << "," << meta.bbox.y << "," << meta.bbox.width << "," << meta.bbox.height << "," << meta.perimeter << "," << meta.area << "\n";
    }
    std::ofstream ofs(path, std::ios::app | std::ios::binary);
    ofs << csv.str();
}
}

void run_vectorize(PipelineContext& ctx) {
    discover_layers(ctx);
    std::vector<VectorMeta> all;
    std::filesystem::path csvPath = ctx.data_work / "vector_meta.csv";
    if (std::filesystem::exists(csvPath)) {
        std::filesystem::remove(csvPath);
    }
    for (const auto& layer : ctx.layers) {
        ctx.log("Vectorising layer " + layer.name);
        cv::Mat mask = cv::imread(layer.mask_path.string(), cv::IMREAD_GRAYSCALE);
        if (mask.empty()) {
            ctx.log("Mask missing for " + layer.name + ", attempting to re-run segmentation");
            run_segment(ctx);
            mask = cv::imread(layer.mask_path.string(), cv::IMREAD_GRAYSCALE);
        }
        if (mask.empty()) {
            ctx.log("Unable to vectorise layer " + layer.name + " due to missing mask");
            continue;
        }
        std::vector<std::vector<cv::Point>> contours;
        cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
        std::vector<VectorMeta> metas;
        for (size_t i = 0; i < contours.size(); ++i) {
            if (contours[i].size() < 3) continue;
            VectorMeta meta;
            meta.track_id = layer.name + "_" + std::to_string(i);
            meta.layer = layer.name;
            meta.bbox = cv::boundingRect(contours[i]);
            meta.perimeter = cv::arcLength(contours[i], true);
            meta.area = cv::contourArea(contours[i]);
            metas.push_back(meta);
        }
        write_svg(layer.svg_path, mask.size(), contours);
        write_dxf(layer.dxf_path, contours);
        append_meta_csv(csvPath, metas);
        all.insert(all.end(), metas.begin(), metas.end());

        if (ctx.tools.count("potrace")) {
            auto potrace = ctx.tools["potrace"].string();
            std::ostringstream cmd;
            cmd << "\"" << potrace << "\" \"" << layer.mask_path.string() << "\" -s -o \"" << layer.svg_path.string() << "\"";
            std::system(cmd.str().c_str());
            std::ostringstream cmdDxf;
            cmdDxf << "\"" << potrace << "\" \"" << layer.mask_path.string() << "\" -b dxf -o \"" << layer.dxf_path.string() << "\"";
            std::system(cmdDxf.str().c_str());
        }
    }
    std::ostringstream index;
    index << "{\n  \"generated\": \"" << timestamp() << "\",\n  \"vectors\": [\n";
    for (size_t i = 0; i < all.size(); ++i) {
        const auto& meta = all[i];
        index << "    {\n      \"track_id\": \"" << meta.track_id << "\",\n      \"layer\": \"" << meta.layer << "\",\n      \"bbox\": " << rect_to_string(meta.bbox) << ",\n      \"perimeter\": " << meta.perimeter << ",\n      \"area\": " << meta.area << "\n    }";
        if (i + 1 != all.size()) index << ",";
        index << "\n";
    }
    index << "  ]\n}\n";
    write_text_file(ctx.out_vectors / "index.json", index.str());
}

} // namespace otpcb