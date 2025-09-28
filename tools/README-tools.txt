# External Tools Notes

This file tracks external binaries required by the OpenTwinPCB pipeline. The setup script
will attempt to download or install them automatically. When a tool cannot be fetched the
script records a pointer here while still allowing the build to continue.

* ImageMagick (`magick`): used for optional deskew and resampling during `prep`.
* Potrace (`potrace`): used for raster-to-vector conversion during `vector`.
* Fiji/ImageJ: optional for more advanced preprocessing; currently unused but documented.

Lines prefixed with `MISSING:` are generated automatically.