#include "qgegl_bridge.h"
#include <QDebug>
#include <gegl.h>
#include <babl/babl.h>

namespace {
struct GeglGuard { GeglGuard(){ gegl_init(nullptr,nullptr);} ~GeglGuard(){ gegl_exit(); } };
GeglGuard*& staticGuard(){ static GeglGuard* g=nullptr; return g; }

const Babl* rgba_u8_format(){ static const Babl* f = babl_format("R'G'B'A u8"); return f; }

GeglBuffer* qimageToBuffer(const QImage& in){
    QImage img = in.convertToFormat(QImage::Format_RGBA8888);
    GeglRectangle rect{0,0,img.width(),img.height()};
    GeglBuffer* buf = gegl_buffer_new(&rect, rgba_u8_format());
    gegl_buffer_set(buf, &rect, 0, rgba_u8_format(), img.bits(), img.bytesPerLine());
    return buf;
}

QImage bufferToQImage(GeglBuffer* buf){
    GeglRectangle rect = *gegl_buffer_get_extent(buf);
    QImage out(rect.width, rect.height, QImage::Format_RGBA8888);
    gegl_buffer_get(buf, &rect, 1.0, rgba_u8_format(), out.bits(), out.bytesPerLine(), GEGL_ABYSS_NONE);
    return out;
}

template <typename T>
static void set_g_param(GeglNode* node, const char* key, const QVariant& v){
    if constexpr (std::is_same_v<T, gboolean>){
        gboolean b = (v.toBool()? TRUE: FALSE); g_object_set(node, key, b, nullptr);
    } else if constexpr (std::is_same_v<T, gdouble>){
        gdouble d = v.toDouble(); g_object_set(node, key, d, nullptr);
    } else if constexpr (std::is_same_v<T, gint>){
        gint i = v.toInt(); g_object_set(node, key, i, nullptr);
    } else {
        gdouble d = v.toDouble(); g_object_set(node, key, d, nullptr);
    }
}
} // anon

namespace qgegl {
void init(){ if(!staticGuard()) staticGuard() = new GeglGuard(); }
void shutdown(){ if(staticGuard()){ delete staticGuard(); staticGuard()=nullptr; } }

QImage applyGraph(const QImage& src, const std::function<void(void*,void*,void*)>& build)
{
    init();
    if (src.isNull()) return QImage();

    GeglNode* root = gegl_node_new();
    GeglBuffer* srcBuf = qimageToBuffer(src);
    GeglNode* nSrc = gegl_node_new_child(root, "operation", "gegl:buffer-source", "buffer", srcBuf, nullptr);

    GeglBuffer* dstBuf = gegl_buffer_new(gegl_buffer_get_extent(srcBuf), rgba_u8_format());
    GeglNode* nSink = gegl_node_new_child(root, "operation", "gegl:buffer-sink", "buffer", dstBuf, nullptr);

    build((void*)root, (void*)nSrc, (void*)nSink);
    gegl_node_process(nSink);

    QImage out = bufferToQImage(dstBuf);

    g_object_unref(dstBuf);
    g_object_unref(srcBuf);
    g_object_unref(nSink);
    g_object_unref(nSrc);
    g_object_unref(root);
    return out;
}

QImage gaussianBlur(const QImage& src, double sx, double sy)
{
    return applyGraph(src, [=](void* r, void* s, void* t){
        auto* root = static_cast<GeglNode*>(r);
        auto* nSrc = static_cast<GeglNode*>(s);
        auto* nSink= static_cast<GeglNode*>(t);
        GeglNode* blur = gegl_node_new_child(root, "operation", "gegl:gaussian-blur",
                                             "std-dev-x", (gdouble)sx,
                                             "std-dev-y", (gdouble)sy,
                                             "clip-extent", FALSE, nullptr);
        gegl_node_link_many(nSrc, blur, nSink, nullptr);
    });
}

QImage unsharpMask(const QImage& src, double stdDev, double scale, double threshold)
{
    return applyGraph(src, [=](void* r, void* s, void* t){
        auto* root = static_cast<GeglNode*>(r);
        auto* nSrc = static_cast<GeglNode*>(s);
        auto* nSink= static_cast<GeglNode*>(t);
        GeglNode* op = gegl_node_new_child(root, "operation", "gegl:unsharp-mask",
                                           "std-dev",  (gdouble)stdDev,
                                           "scale",    (gdouble)scale,
                                           "threshold",(gdouble)threshold, nullptr);
        gegl_node_link_many(nSrc, op, nSink, nullptr);
    });
}

QImage applyOp(const QImage& src,
               const QString& opName,
               const QVector<std::pair<QString, QVariant>>& params,
               const QString& op2Name,
               const QVector<std::pair<QString, QVariant>>& params2)
{
    return applyGraph(src, [&](void* r, void* s, void* t){
        auto* root = static_cast<GeglNode*>(r);
        auto* nSrc = static_cast<GeglNode*>(s);
        auto* nSink= static_cast<GeglNode*>(t);

        auto makeNode = [&](const QString& name,
                            const QVector<std::pair<QString, QVariant>>& ps)->GeglNode*{
            if (name.isEmpty()) return nullptr;
            GeglNode* n = gegl_node_new_child(root, "operation", name.toUtf8().constData(), nullptr);
            for (const auto& kv : ps){
                const QByteArray k = kv.first.toUtf8();
                const QVariant& v  = kv.second;
                if (v.typeId()==QMetaType::Bool)           set_g_param<gboolean>(n, k.constData(), v);
                else if (v.canConvert<double>())           set_g_param<gdouble>(n, k.constData(), v);
                else if (v.canConvert<int>())              set_g_param<gint>(n, k.constData(), v);
            }
            return n;
        };

        GeglNode* a = makeNode(opName,  params);
        GeglNode* b = makeNode(op2Name, params2);

        if (a && b)       gegl_node_link_many(nSrc, a, b, nSink, nullptr);
        else if (a)       gegl_node_link_many(nSrc, a, nSink, nullptr);
        else if (b)       gegl_node_link_many(nSrc, b, nSink, nullptr);
        else              gegl_node_link_many(nSrc, nSink, nullptr);
    });
}
}
