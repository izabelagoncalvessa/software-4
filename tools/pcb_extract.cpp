#include <opencv2/opencv.hpp>
#include <iostream>
using namespace cv;
using std::string;

static void de_overlay(Mat &bgr){
    Mat hsv; cvtColor(bgr, hsv, COLOR_BGR2HSV);
    std::vector<Mat> ch; split(hsv,ch);
    Mat satMask, valMask; threshold(ch[1], satMask, 70, 255, THRESH_BINARY);
    threshold(ch[2], valMask, 40, 255, THRESH_BINARY);
    Mat mask = satMask & valMask;
    Mat blue1, blue2;
    inRange(hsv, Scalar(100,40,40), Scalar(140,255,255), blue1);
    inRange(hsv, Scalar(130,40,40), Scalar(170,255,255), blue2);
    mask |= (blue1 | blue2);
    morphologyEx(mask, mask, MORPH_OPEN, getStructuringElement(MORPH_ELLIPSE, Size(3,3)));
    inpaint(bgr, mask, bgr, 3, INPAINT_TELEA);
}

int main(int argc, char** argv){
    if(argc < 3){
        std::cout << "Usage:\n  pcb_extract <input> <output_mask.png> [--de-overlay]\n"; return 1;
    }
    string input = argv[1], output = argv[2]; bool doDeOverlay=false;
    for(int i=3;i<argc;i++) if(string(argv[i])=="--de-overlay") doDeOverlay=true;

    Mat img = imread(input, IMREAD_COLOR);
    if(img.empty()){ std::cerr<<"Erro ao abrir "<<input<<"\n"; return 2; }
    if(doDeOverlay) de_overlay(img);

    Mat gray; cvtColor(img, gray, COLOR_BGR2GRAY);
    Ptr<CLAHE> clahe = createCLAHE(4.0, Size(8,8));
    Mat enhanced; clahe->apply(gray, enhanced);

    int BIL_D   = std::atoi(std::getenv("BIL_D") ? std::getenv("BIL_D") : "5");
    double BIL_S= std::atof(std::getenv("BIL_S") ? std::getenv("BIL_S") : "75");
    double BIL_R= std::atof(std::getenv("BIL_R") ? std::getenv("BIL_R") : "75");
    Mat smoothed; bilateralFilter(enhanced, smoothed, BIL_D, BIL_S, BIL_R);

    int BLOCK = std::max(3, std::atoi(std::getenv("BLOCK") ? std::getenv("BLOCK") : "15"));
    if(BLOCK%2==0) BLOCK++;  // precisa ser ímpar
    double C = std::atof(std::getenv("C") ? std::getenv("C") : "4");

    Mat binary;
    adaptiveThreshold(smoothed, binary, 255, ADAPTIVE_THRESH_GAUSSIAN_C, THRESH_BINARY_INV, BLOCK, C);

    int MORPH = std::max(1, std::atoi(std::getenv("MORPH") ? std::getenv("MORPH") : "2"));
    Mat k = getStructuringElement(MORPH_ELLIPSE, Size(MORPH, MORPH));
    morphologyEx(binary, binary, MORPH_OPEN,  k);
    morphologyEx(binary, binary, MORPH_CLOSE, k);

    if(!imwrite(output, binary)){ std::cerr<<"Erro ao salvar "<<output<<"\n"; return 3; }
    return 0;
}
