// OpenTwinPCB - Segmentation Pipeline (corrigido)
#pragma once
#include <opencv2/core.hpp>
#include <vector>

namespace otpcb {

cv::Mat preprocessToLab(const cv::Mat &input, cv::Mat *maskSpecular = nullptr);
/** Executa GrabCut. Aceita LAB (CV_32FC3) ou RGB (CV_8UC3) e converte p/ CV_8UC3. */
cv::Mat grabCutSegment(const cv::Mat &img3c, const cv::Mat &userMask, int iterations = 2);
/** Limpa ruído e fecha pequenos gaps. */
cv::Mat postProcessMask(const cv::Mat &mask, int minArea = 20, int closingRadius = 1);

/** Skeleton (afinamento) – opcional. */
void thinningZhangSuen(cv::Mat &binary);

struct GraphNode { int index; enum Type { Junction, Endpoint } type; int x; int y; };
struct GraphEdge { int source; int target; std::vector<cv::Point> path; };
void extractGraph(const cv::Mat &skeleton, std::vector<GraphNode> &nodes, std::vector<GraphEdge> &edges);

} // namespace otpcb
