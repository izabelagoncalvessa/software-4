#include "opentwinpcb.hpp"

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/features2d.hpp>
#include <opencv2/calib3d.hpp>

#include <chrono>
#include <iomanip>
#include <sstream>
#include <cstdlib>

namespace otpcb {

namespace {
std::filesystem::path find_command(const std::vector<std::string>& names, const std::vector<std::filesystem::path>& hints) {
    for (const auto& hint : hints) {
        for (const auto& name : names) {
            auto candidate = hint / name;
            std::error_code ec;
            if (!candidate.empty() && std::filesystem::exists(candidate, ec)) {
                return std::filesystem::weakly_canonical(candidate, ec);
            }
        }
    }
    for (const auto& name : names) {
        std::error_code ec;
        auto p = std::filesystem::path(name);
        if (std::filesystem::exists(p, ec)) {
            return std::filesystem::weakly_canonical(p, ec);
        }
    }
    return {};
}

cv::Mat apply_orb_alignment(const cv::Mat& reference, const cv::Mat& target) {
    if (reference.empty() || target.empty()) {
        return target.clone();
    }
    auto orb = cv::ORB::create();
    std::vector<cv::KeyPoint> kp1, kp2;
    cv::Mat desc1, desc2;
    orb->detectAndCompute(reference, cv::noArray(), kp1, desc1);
    orb->detectAndCompute(target, cv::noArray(), kp2, desc2);
    if (desc1.empty() || desc2.empty()) {
        return target.clone();
    }
    auto matcher = cv::BFMatcher::create(cv::NORM_HAMMING, true);
    std::vector<cv::DMatch> matches;
    matcher->match(desc1, desc2, matches);
    if (matches.size() < 4) {
        return target.clone();
    }
    std::vector<cv::Point2f> refPts, tgtPts;
    refPts.reserve(matches.size());
    tgtPts.reserve(matches.size());
    for (const auto& m : matches) {
        refPts.push_back(kp1[m.queryIdx].pt);
        tgtPts.push_back(kp2[m.trainIdx].pt);
    }
    cv::Mat H = cv::findHomography(tgtPts, refPts, cv::RANSAC);
    if (H.empty()) {
        return target.clone();
    }
    cv::Mat aligned;
    cv::warpPerspective(target, aligned, H, reference.size());
    return aligned;
}
}

std::string timestamp() {
    auto now = std::chrono::system_clock::now();
    auto tt = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &tt);
#else
    localtime_r(&tt, &tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y%m%d-%H%M%S");
    return oss.str();
}

bool ensure_directory(const std::filesystem::path& dir) {
    if (dir.empty()) {
        return false;
    }
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return std::filesystem::exists(dir, ec);
}

std::string read_text_file(const std::filesystem::path& path) {
    if (!std::filesystem::exists(path)) {
        return {};
    }
    std::ifstream ifs(path, std::ios::binary);
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return oss.str();
}

bool write_text_file(const std::filesystem::path& path, const std::string& content) {
    ensure_directory(path.parent_path());
    if (std::filesystem::exists(path)) {
        if (read_text_file(path) == content) {
            return false;
        }
    }
    std::ofstream ofs(path, std::ios::binary);
    ofs << content;
    return true;
}

std::filesystem::path powershell_path() {
#if defined(_WIN32)
    std::vector<std::filesystem::path> candidates{
        std::filesystem::path("C:/Program Files/PowerShell/7/pwsh.exe"),
        std::filesystem::path("C:/Program Files/PowerShell/7/powershell.exe"),
        std::filesystem::path("C:/Windows/System32/WindowsPowerShell/v1.0/powershell.exe"),
        std::filesystem::path("pwsh.exe"),
        std::filesystem::path("powershell.exe")
    };
    for (const auto& c : candidates) {
        std::error_code ec;
        if (std::filesystem::exists(c, ec)) {
            return std::filesystem::weakly_canonical(c, ec);
        }
    }
    return std::filesystem::path("powershell.exe");
#else
    return std::filesystem::path("pwsh");
#endif
}

void PipelineContext::log(const std::string& message) {
    std::cout << "[" << command << "] " << message << std::endl;
    if (log_stream.is_open()) {
        log_stream << timestamp() << " " << message << std::endl;
    }
}

cv::Mat create_synthetic_board(int width, int height, const std::string& layer_name) {
    cv::Mat canvas(height, width, CV_8UC3, cv::Scalar(40, 40, 40));
    cv::Scalar color = layer_name.find("bottom") != std::string::npos ? cv::Scalar(0, 140, 200) : cv::Scalar(0, 200, 0);
    for (int i = 0; i < 6; ++i) {
        int offset = 30 + i * 40;
        cv::line(canvas, cv::Point(offset, 10), cv::Point(width - offset, height - 10), color, 10);
        cv::line(canvas, cv::Point(10, offset), cv::Point(width - 10, height - offset), color, 6);
    }
    cv::circle(canvas, cv::Point(width / 2, height / 2), 35, cv::Scalar(200, 200, 200), -1);
    cv::putText(canvas, layer_name, cv::Point(40, height - 40), cv::FONT_HERSHEY_SIMPLEX, 1.2, cv::Scalar(240, 240, 240), 2);
    return canvas;
}

PipelineContext make_context(const std::string& command) {
    PipelineContext ctx;
    ctx.command = command;
    std::filesystem::path root;
    if (const char* env = std::getenv("OTPCB_ROOT")) {
        root = env;
    }
    if (root.empty()) {
        root = std::filesystem::current_path();
    }
    if (!std::filesystem::exists(root)) {
        root = std::filesystem::current_path();
    }
    ctx.root = std::filesystem::weakly_canonical(root);
    ctx.data_input = ctx.root / "data" / "input";
    ctx.data_work = ctx.root / "data" / "work";
    ctx.data_out = ctx.root / "data" / "out";
    ctx.out_vectors = ctx.data_out / "vectors";
    ctx.out_nets = ctx.data_out / "nets";
    ctx.out_twin = ctx.data_out / "twin";
    ensure_directory(ctx.data_input);
    ensure_directory(ctx.data_work);
    ensure_directory(ctx.out_vectors);
    ensure_directory(ctx.out_nets);
    ensure_directory(ctx.out_twin);
    ensure_directory(ctx.root / "logs");
    auto stamp = timestamp();
    ctx.log_dir = ctx.root / "logs" / stamp;
    ensure_directory(ctx.log_dir);
    ctx.log_file = ctx.log_dir / (command + ".log");
    ctx.log_stream.open(ctx.log_file, std::ios::app);
    ctx.log("Context initialised at " + ctx.root.string());

    std::vector<std::filesystem::path> hints{
        ctx.root / "external",
        ctx.root / "external" / "ImageMagick",
        ctx.root / "external" / "potrace"
    };
    auto magick = find_command({"magick.exe", "magick"}, hints);
    if (!magick.empty()) ctx.tools["magick"] = magick;
    auto potrace = find_command({"potrace.exe", "potrace"}, hints);
    if (!potrace.empty()) ctx.tools["potrace"] = potrace;
    return ctx;
}

void discover_layers(PipelineContext& ctx) {
    ctx.layers.clear();
    std::vector<std::string> names;
    if (std::filesystem::exists(ctx.data_input)) {
        for (const auto& entry : std::filesystem::directory_iterator(ctx.data_input)) {
            if (!entry.is_regular_file()) continue;
            auto ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp" || ext == ".tif" || ext == ".tiff") {
                names.push_back(entry.path().stem().string());
            }
        }
    }
    if (names.empty()) {
        names = {"top", "bottom"};
    }
    for (const auto& name : names) {
        LayerArtifact art;
        art.name = name;
        art.input_image = ctx.data_input / (name + ".png");
        art.prepared_image = ctx.data_work / (name + "_prep.png");
        art.mask_path = ctx.data_work / (name + "_mask.pbm");
        art.svg_path = ctx.out_vectors / (name + ".svg");
        art.dxf_path = ctx.out_vectors / (name + ".dxf");
        art.metadata_path = ctx.data_work / (name + "_meta.json");
        ctx.layers.push_back(art);
    }
    ctx.log("Discovered " + std::to_string(ctx.layers.size()) + " layer(s)");
}

void run_prep(PipelineContext& ctx) {
    discover_layers(ctx);
    cv::Mat reference;
    for (auto& layer : ctx.layers) {
        ctx.log("Preparing layer " + layer.name);
        cv::Mat image = cv::imread(layer.input_image.string(), cv::IMREAD_COLOR);
        if (image.empty()) {
            ctx.log("Input missing for " + layer.name + ", generating synthetic sample");
            image = create_synthetic_board(1200, 900, layer.name);
            ensure_directory(layer.input_image.parent_path());
            cv::imwrite(layer.input_image.string(), image);
        }
        cv::Mat processed;
        cv::resize(image, processed, cv::Size(), 0.5, 0.5, cv::INTER_AREA);
        if (layer.name.find("bottom") != std::string::npos) {
            cv::flip(processed, processed, 1);
        }
        if (!reference.empty() && processed.size() == reference.size()) {
            processed = apply_orb_alignment(reference, processed);
        }
        if (reference.empty()) {
            reference = processed.clone();
        }
        cv::Mat lab;
        cv::cvtColor(processed, lab, cv::COLOR_BGR2Lab);
        std::vector<cv::Mat> channels;
        cv::split(lab, channels);
        auto clahe = cv::createCLAHE(3.0, cv::Size(8, 8));
        clahe->apply(channels[0], channels[0]);
        cv::merge(channels, lab);
        cv::cvtColor(lab, processed, cv::COLOR_Lab2BGR);
        ensure_directory(layer.prepared_image.parent_path());
        cv::imwrite(layer.prepared_image.string(), processed);
        std::ostringstream meta;
        meta << "{\n  \"layer\": \"" << layer.name << "\",\n  \"prepared_at\": \"" << timestamp() << "\",\n  \"source\": \"" << layer.input_image.string() << "\",\n  \"tools\": {\n    \"magick\": \"";
        if (ctx.tools.count("magick")) {
            meta << ctx.tools["magick"].string();
        }
        meta << "\"\n  }\n}\n";
        write_text_file(layer.metadata_path, meta.str());
    }
}

void run_segment(PipelineContext& ctx) {
    discover_layers(ctx);
    for (const auto& layer : ctx.layers) {
        ctx.log("Segmenting layer " + layer.name);
        cv::Mat source = cv::imread(layer.prepared_image.string(), cv::IMREAD_COLOR);
        if (source.empty()) {
            source = cv::imread(layer.input_image.string(), cv::IMREAD_COLOR);
        }
        if (source.empty()) {
            ctx.log("Unable to load image for " + layer.name);
            continue;
        }
        cv::Mat lab;
        cv::cvtColor(source, lab, cv::COLOR_BGR2Lab);
        std::vector<cv::Mat> channels;
        cv::split(lab, channels);
        auto clahe = cv::createCLAHE(3.0, cv::Size(8, 8));
        clahe->apply(channels[0], channels[0]);
        cv::Mat L = channels[0];
        cv::Mat blurred;
        cv::GaussianBlur(L, blurred, cv::Size(5, 5), 0);
        cv::Mat mask;
        cv::threshold(blurred, mask, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
        cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
        cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel);
        cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, kernel);
        ensure_directory(layer.mask_path.parent_path());
        cv::imwrite(layer.mask_path.string(), mask);
    }
}

} // namespace otpcb