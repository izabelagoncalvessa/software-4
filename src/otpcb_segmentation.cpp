#include "otpcb_segmentation.h"
#include <opencv2/imgproc.hpp>
#include <opencv2/photo.hpp>
#include <queue>
#include <set>

namespace otpcb {
using namespace cv;

Mat preprocessToLab(const Mat &input, Mat *maskSpecular) {
    CV_Assert(input.type()==CV_8UC3);
    Mat floatRgb; input.convertTo(floatRgb, CV_32FC3, 1.0/255.0);
    Mat lab; cvtColor(floatRgb, lab, COLOR_RGB2Lab);

    std::vector<Mat> ch; split(lab, ch); // L,a,b em float
    Mat L=ch[0], a=ch[1], b=ch[2];
    Mat chroma; magnitude(a,b,chroma);
    Mat specMask = (L > 90) & (chroma < 5); // heurística simples
    Mat spec8; specMask.convertTo(spec8, CV_8UC1, 255);

    if (countNonZero(spec8) > 0) {
        Mat inpainted; Mat input8=input.clone();
        inpaint(input8, spec8, inpainted, 3.0, INPAINT_TELEA);
        Mat floatInp; inpainted.convertTo(floatInp, CV_32FC3, 1.0/255.0);
        cvtColor(floatInp, lab, COLOR_RGB2Lab);
    }
    if (maskSpecular) *maskSpecular = spec8;
    return lab; // CV_32FC3
}

static Mat ensure8UC3ForGrabCut(const Mat &img3c) {
    if (img3c.type()==CV_8UC3) return img3c;
    CV_Assert(img3c.type()==CV_32FC3);       // espera LAB float
    Mat rgbFloat; cvtColor(img3c, rgbFloat, COLOR_Lab2RGB);
    Mat rgb8; rgbFloat.convertTo(rgb8, CV_8UC3, 255.0);
    return rgb8;
}

Mat grabCutSegment(const Mat &img3c, const Mat &userMask, int iterations) {
    CV_Assert(userMask.type()==CV_8UC1);
    Mat rgb8 = ensure8UC3ForGrabCut(img3c);
    Mat gcMask; userMask.copyTo(gcMask);
    Mat bg, fg;
    grabCut(rgb8, gcMask, Rect(), bg, fg, iterations, GC_INIT_WITH_MASK);
    Mat bin(rgb8.rows, rgb8.cols, CV_8UC1, Scalar(0));
    for(int y=0;y<gcMask.rows;++y){
        const uchar* m=gcMask.ptr<uchar>(y); uchar* b=bin.ptr<uchar>(y);
        for(int x=0;x<gcMask.cols;++x){ uchar L=m[x];
            b[x]=(L==GC_FGD||L==GC_PR_FGD)?255:0; }
    }
    return bin;
}

Mat postProcessMask(const Mat &mask, int minArea, int closingRadius) {
    CV_Assert(mask.type()==CV_8UC1);
    Mat labels, stats, centroids;
    int n=connectedComponentsWithStats(mask, labels, stats, centroids, 8, CV_32S);
    Mat cleaned=Mat::zeros(mask.size(), CV_8UC1);
    for(int i=1;i<n;++i){
        int area=stats.at<int>(i, CC_STAT_AREA);
        if(area>=minArea){
            for(int y=0;y<labels.rows;++y){
                const int* L=labels.ptr<int>(y); uchar* C=cleaned.ptr<uchar>(y);
                for(int x=0;x<labels.cols;++x) if(L[x]==i) C[x]=255;
            }
        }
    }
    if (closingRadius>0){
        int k=2*closingRadius+1;
        Mat kernel=getStructuringElement(MORPH_ELLIPSE, Size(k,k));
        morphologyEx(cleaned, cleaned, MORPH_CLOSE, kernel);
    }
    return cleaned;
}

// --- thinning Zhang–Suen (compacto) ---
static uchar nbh(const Mat& im,int y,int x){uchar n=0;for(int i=-1;i<=1;++i)for(int j=-1;j<=1;++j){if(!i&&!j)continue;if(im.at<uchar>(y+i,x+j)>0)++n;}return n;}
static uchar trans(const Mat& im,int y,int x){int p2=im.at<uchar>(y-1,x)>0,p3=im.at<uchar>(y-1,x+1)>0,p4=im.at<uchar>(y,x+1)>0,p5=im.at<uchar>(y+1,x+1)>0,p6=im.at<uchar>(y+1,x)>0,p7=im.at<uchar>(y+1,x-1)>0,p8=im.at<uchar>(y,x-1)>0,p9=im.at<uchar>(y-1,x-1)>0;std::vector<int>s={p2,p3,p4,p5,p6,p7,p8,p9,p2};int t=0;for(size_t i=0;i+1<s.size();++i)if(s[i]==0&&s[i+1]==1)++t;return t;}
void thinningZhangSuen(Mat &im){CV_Assert(im.type()==CV_8UC1);Mat img;im.copyTo(img);img/=255;bool ch;do{ch=false;std::vector<Point> rm;for(int y=1;y<img.rows-1;++y){uchar* r=img.ptr<uchar>(y);for(int x=1;x<img.cols-1;++x){if(r[x]!=1)continue;uchar n=nbh(img,y,x);if(n<2||n>6)continue;if(trans(img,y,x)!=1)continue;int p2=img.at<uchar>(y-1,x),p4=img.at<uchar>(y,x+1),p6=img.at<uchar>(y+1,x),p8=img.at<uchar>(y,x-1);if(p2*p4*p6!=0)continue;if(p4*p6*p8!=0)continue;rm.push_back(Point(x,y));}}for(const auto&pt:rm){img.at<uchar>(pt.y,pt.x)=0;ch=true;}rm.clear();for(int y=1;y<img.rows-1;++y){uchar* r=img.ptr<uchar>(y);for(int x=1;x<img.cols-1;++x){if(r[x]!=1)continue;uchar n=nbh(img,y,x);if(n<2||n>6)continue;if(trans(img,y,x)!=1)continue;int p2=img.at<uchar>(y-1,x),p4=img.at<uchar>(y,x+1),p6=img.at<uchar>(y+1,x),p8=img.at<uchar>(y,x-1);if(p2*p4*p8!=0)continue;if(p2*p6*p8!=0)continue;rm.push_back(Point(x,y));}}for(const auto&pt:rm){img.at<uchar>(pt.y,pt.x)=0;ch=true;}}while(ch);img*=255;img.copyTo(im);}

void extractGraph(const Mat &sk, std::vector<GraphNode>&nodes, std::vector<GraphEdge>&edges){
    CV_Assert(sk.type()==CV_8UC1);
    Mat vis=Mat::zeros(sk.size(),CV_8UC1);
    auto FG=[&](int y,int x){return sk.at<uchar>(y,x)>0;};
    auto deg8=[&](int y,int x){int c=0;for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){if(!dy&&!dx)continue;int ny=y+dy,nx=x+dx;if(ny>=0&&ny<sk.rows&&nx>=0&&nx<sk.cols&&FG(ny,nx))++c;}return c;};
    std::vector<std::vector<int>> idx(sk.rows,std::vector<int>(sk.cols,-1));
    for(int y=0;y<sk.rows;++y)for(int x=0;x<sk.cols;++x)if(FG(y,x)){int d=deg8(y,x);if(d==1||d>2){GraphNode n; n.index=(int)nodes.size(); n.type=(d==1)?GraphNode::Endpoint:GraphNode::Junction; n.x=x; n.y=y; nodes.push_back(n); idx[y][x]=n.index;}}
    auto isNode=[&](int y,int x){return idx[y][x]>=0;};
    const std::vector<Point> D={Point(-1,-1),Point(0,-1),Point(1,-1),Point(-1,0),Point(1,0),Point(-1,1),Point(0,1),Point(1,1)};
    for(const auto&node: nodes){
        Point start(node.x,node.y);
        for(const auto &d: D){
            Point nb=start+d; if(nb.x<0||nb.x>=sk.cols||nb.y<0||nb.y>=sk.rows) continue;
            if(!FG(nb.y,nb.x)) continue;
            if(isNode(nb.y,nb.x)){ if(idx[nb.y][nb.x]<=node.index) continue; GraphEdge e{node.index, idx[nb.y][nb.x], {start,nb}}; edges.push_back(e); continue; }
            if(vis.at<uchar>(nb.y,nb.x)) continue;
            std::vector<Point> path{start,nb}; Point cur=nb, prev=start; vis.at<uchar>(cur.y,cur.x)=1;
            while(true){
                bool ok=false;
                for(const auto &d2: D){ Point nx=cur+d2; if(nx.x<0||nx.x>=sk.cols||nx.y<0||nx.y>=sk.rows) continue;
                    if(!FG(nx.y,nx.x)) continue; if(nx==prev) continue; if(vis.at<uchar>(nx.y,nx.x)) continue;
                    prev=cur; cur=nx; vis.at<uchar>(cur.y,cur.x)=1; path.push_back(cur); ok=true; break; }
                if(!ok) break; if(isNode(cur.y,cur.x)) break;
            }
            if(isNode(cur.y,cur.x)){ int t=idx[cur.y][cur.x]; if(t!=node.index){ GraphEdge e{node.index,t,path}; edges.push_back(e);} }
        }
    }
}
} // namespace otpcb
