#include "engine.h"
#include <opencv2/imgproc.hpp>
#include <opencv2/photo.hpp>
using namespace cv; using std::function;
namespace OpenTwin {
static void prog(function<void(int)> cb,int v){ if(cb) cb(v); }
cv::Mat segment_traces(const cv::Mat& bgrInput, const cv::Mat& seedMask8u,
                       const EngineParams& p, function<void(int)> progress){
    CV_Assert(!bgrInput.empty());
    Mat bgr; if(bgrInput.type()!=CV_8UC3) { bgrInput.convertTo(bgr, CV_8UC3); } else bgr=bgrInput.clone();
    prog(progress,5);
    // 1) equalização por canal no HSV ajuda a separar cobre/resina
    Mat hsv; cvtColor(bgr, hsv, COLOR_BGR2HSV);
    std::vector<Mat> ch; split(hsv,ch);
    equalizeHist(ch[2], ch[2]); merge(ch,hsv);
    Mat prep; cvtColor(hsv, prep, COLOR_HSV2BGR);
    prog(progress,15);
    // 2) redução de ruído leve
    Mat den; bilateralFilter(prep, den, 7, 40, 7);
    // 3) mapa de probabilidade de trilha por threshold adaptativo no canal V
    split(cvtColor(den, hsv, COLOR_BGR2HSV), ch);
    Mat v = ch[2];
    Mat th; adaptiveThreshold(v, th, 255, ADAPTIVE_THRESH_MEAN_C, THRESH_BINARY, 35, -5);
    // 4) morfologia para unir lacunas finas
    int k = std::max(1, p.min_trace_width_px/2);
    Mat kernel = getStructuringElement(MORPH_RECT, Size(2*k+1,1));
    morphologyEx(th, th, MORPH_CLOSE, kernel, Point(-1,-1), 1);
    kernel = getStructuringElement(MORPH_RECT, Size(1,2*k+1));
    morphologyEx(th, th, MORPH_CLOSE, kernel, Point(-1,-1), 1);
    prog(progress,35);
    // 5) GrabCut guiado por sementes (0=bg,1=fg) – exige 8UC3
    Mat gcMask(bgr.size(), CV_8UC1, Scalar(GC_PR_BGD));
    if(!seedMask8u.empty()){
        for(int y=0;y<seedMask8u.rows;y++){
            const uchar* s = seedMask8u.ptr<uchar>(y);
            uchar* g = gcMask.ptr<uchar>(y);
            for(int x=0;x<seedMask8u.cols;x++){
                if(s[x]==2) g[x]=GC_FGD;       // azul = fg
                else if(s[x]==1) g[x]=GC_BGD;  // vermelho = bg
                else if(th.at<uchar>(y,x)>0) g[x]=GC_PR_FGD;
            }
        }
    }
    Rect rect(5,5,bgr.cols-10,std::max(1,bgr.rows-10));
    Mat bgd, fgd;
    grabCut(bgr, gcMask, rect, bgd, fgd, 2, GC_INIT_WITH_MASK);
    prog(progress,70);
    Mat mask = (gcMask==GC_FGD)|(gcMask==GC_PR_FGD);
    // 6) pós-processo: abrir/fechar, remover áreas pequenas
    morphologyEx(mask, mask, MORPH_OPEN, getStructuringElement(MORPH_ELLIPSE, Size(3,3)));
    morphologyEx(mask, mask, MORPH_CLOSE, getStructuringElement(MORPH_RECT, Size(3,3)));
    // remover blobs pequenos
    Mat labels, stats, cent; int n = connectedComponentsWithStats(mask, labels, stats, cent, 8, CV_32S);
    Mat out(mask.size(), CV_8UC1, Scalar(0));
    for(int i=1;i<n;i++){ if(stats.at<int>(i,CC_STAT_AREA) >= p.min_trace_width_px*8) out.setTo(255, labels==i); }
    prog(progress,100);
    return out;
}
}
