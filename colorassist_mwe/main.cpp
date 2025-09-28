#include <QImageReader>
int main(int argc, char** argv) {
    QImageReader::setAllocationLimit(0); // remove o limite de 256 MB
    QApplication app(argc, argv);
    ...
}
