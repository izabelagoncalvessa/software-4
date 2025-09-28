#include "opentwinpcb.hpp"

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <sstream>

namespace otpcb {

void run_vias(PipelineContext& ctx) {
    discover_layers(ctx);
    std::vector<std::string> records;
    records.push_back("via_id,x,y,diameter,layers");
    int viaCounter = 0;
    std::ostringstream json;
    json << "{\n  \"generated\": \"" << timestamp() << "\",\n  \"vias\": [\n";
    bool first = true;
    for (const auto& layer : ctx.layers) {
        ctx.log("Detecting vias on " + layer.name);
        cv::Mat source = cv::imread(layer.prepared_image.string(), cv::IMREAD_GRAYSCALE);
        if (source.empty()) {
            source = cv::imread(layer.input_image.string(), cv::IMREAD_GRAYSCALE);
        }
        if (source.empty()) continue;
        cv::Mat blurred;
        cv::GaussianBlur(source, blurred, cv::Size(9, 9), 2);
        std::vector<cv::Vec3f> circles;
        cv::HoughCircles(blurred, circles, cv::HOUGH_GRADIENT, 1, 50, 150, 30, 4, 60);
        for (const auto& c : circles) {
            std::string viaId = "via" + std::to_string(viaCounter++);
            if (!first) json << ",\n";
            first = false;
            json << "    {\n      \"id\": \"" << viaId << "\",\n      \"x\": " << c[0] << ",\n      \"y\": " << c[1] << ",\n      \"diameter\": " << c[2] * 2 << ",\n      \"layers\": [\"" << layer.name << "\"]\n    }";
            std::ostringstream csvLine;
            csvLine << viaId << "," << c[0] << "," << c[1] << "," << c[2] * 2 << "," << layer.name;
            records.push_back(csvLine.str());
        }
    }
    json << "\n  ]\n}\n";
    write_text_file(ctx.data_out / "vias.json", json.str());
    std::ostringstream csvContent;
    for (const auto& line : records) {
        csvContent << line << "\n";
    }
    write_text_file(ctx.data_work / "vias.csv", csvContent.str());
}

} // namespace otpcb