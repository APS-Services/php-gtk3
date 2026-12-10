
#include "GdkPixbuf.h"

/**
 * Constructor
 */
GdkPixbuf_::GdkPixbuf_() = default;

/**
 * Copy (clone $pixbuf): the copy holds a reference of its own, else both would drop the same one
 */
GdkPixbuf_::GdkPixbuf_(const GdkPixbuf_ &other) : Php::Base(other), instance(other.instance) {
  if (instance != nullptr) {
    g_object_ref(instance);
  }
}

/**
 * Destructor: drops the reference the wrapper holds. Every place that wraps a pixbuf hands it one of
 * its own: a constructor's, or one taken with g_object_ref() where GTK only lends the pixbuf (getters)
 */
GdkPixbuf_::~GdkPixbuf_() {
  if (instance != nullptr) {
    g_object_unref(instance);
  }
}

/**
 * Return original GtkWidget
 */
GdkPixbuf *GdkPixbuf_::get_instance() {
  return instance;
}

/**
 * Set the original GdkPixbuf
 */
void GdkPixbuf_::set_instance(GdkPixbuf *pased_pixbuf) {
  instance = pased_pixbuf;
}

/**
 *  PHP Constructor
 */
void GdkPixbuf_::__construct(Php::Parameters &parameters) {}

Php::Value GdkPixbuf_::new_from_file(Php::Parameters &parameters) {
  std::string filename = parameters[0];

  // Create pixbuff
  GdkPixbuf *l_pixbuf = gdk_pixbuf_new_from_file(filename.c_str(), nullptr);

  // Create the PHP-GTK object and set GTK object
  GdkPixbuf_ *pixbuf_ = new GdkPixbuf_();
  pixbuf_->set_instance(l_pixbuf);

  // Return PHP-GTK object
  return Php::Object("GdkPixbuf", pixbuf_);
}

Php::Value GdkPixbuf_::new_from_gd(Php::Parameters &parameters) {
  Php::Value image = parameters[0];

  // PHP 8 hands out a GdImage object where PHP 5 had a "gd" resource
  if (!image.instanceOf("GdImage")) {
    throw Php::Exception("GdkPixbuf::new_from_gd() expects a GdImage");
  }

  // Let GD encode the image for us. imagepng() without a filename writes to
  // the output, so catch it in an output buffer instead of sending it to the
  // browser or the terminal.
  Php::call("ob_start");
  bool encoded = Php::call("imagepng", image);
  std::string png = Php::call("ob_get_clean");

  if (!encoded || png.empty()) {
    throw Php::Exception("GdkPixbuf::new_from_gd() could not encode the GdImage");
  }

  // Feed the encoded image to a loader, which turns the bytes into a pixbuf
  GdkPixbufLoader *loader = gdk_pixbuf_loader_new();
  GError *error = nullptr;

  if (!gdk_pixbuf_loader_write(loader, (const guchar *)png.data(), png.size(), &error) ||
      !gdk_pixbuf_loader_close(loader, &error)) {
    std::string message = error != nullptr ? error->message : "unknown error";
    if (error != nullptr) g_error_free(error);
    g_object_unref(loader);

    throw Php::Exception("GdkPixbuf::new_from_gd() could not read the encoded image: " + message);
  }

  // The loader owns the pixbuf, so take a reference of our own before the
  // loader goes away
  GdkPixbuf *l_pixbuf = gdk_pixbuf_loader_get_pixbuf(loader);
  if (l_pixbuf != nullptr) g_object_ref(l_pixbuf);
  g_object_unref(loader);

  if (l_pixbuf == nullptr) {
    throw Php::Exception("GdkPixbuf::new_from_gd() received no image from the loader");
  }

  // Create the PHP-GTK object and set GTK object
  GdkPixbuf_ *pixbuf_ = new GdkPixbuf_();
  pixbuf_->set_instance(l_pixbuf);

  // Return PHP-GTK object
  return Php::Object("GdkPixbuf", pixbuf_);
}

Php::Value GdkPixbuf_::new_from_bytes(Php::Parameters &parameters) {
  if (parameters.size() < 7) {
    throw Php::Exception(
        "GdkPixbuf::new_from_bytes() expects data, colorspace, has_alpha, bits_per_sample, width, "
        "height and rowstride");
  }
  if (!parameters[0].isString()) {
    throw Php::Exception("GdkPixbuf::new_from_bytes(): data must be a string");
  }

  int colorspace = parameters[1];
  bool has_alpha = parameters[2];
  int bits_per_sample = parameters[3];
  int64_t width = parameters[4];
  int64_t height = parameters[5];
  int64_t rowstride = parameters[6];

  // GDK only checks these with g_return_val_if_fail(), which logs a critical and returns NULL; a
  // PHP exception says what is wrong instead of handing back an empty pixbuf
  if (colorspace != GDK_COLORSPACE_RGB || bits_per_sample != 8) {
    throw Php::Exception(
        "GdkPixbuf::new_from_bytes(): only GdkColorspace::RGB with 8 bits per sample");
  }
  // Each bound before its product: a PHP integer of any size must not overflow the arithmetic
  int channels = has_alpha ? 4 : 3;
  if (width <= 0 || height <= 0 || width > G_MAXINT / channels || height > G_MAXINT ||
      rowstride > G_MAXINT || rowstride < width * channels) {
    throw Php::Exception("GdkPixbuf::new_from_bytes(): width, height or rowstride out of range");
  }
  // The last row needs no padding to the full rowstride; at most G_MAXINT * G_MAXINT, which int64_t holds
  int64_t needed = rowstride * (height - 1) + width * channels;
  int64_t given = parameters[0].size();
  if (given < needed) {
    throw Php::Exception("GdkPixbuf::new_from_bytes(): data has " + std::to_string(given) +
                         " bytes, " + std::to_string(needed) + " needed");
  }

  // g_bytes_new() copies: the PHP string may go away while the pixbuf lives on
  GBytes *bytes = g_bytes_new(parameters[0].rawValue(), given);
  GdkPixbuf *l_pixbuf = gdk_pixbuf_new_from_bytes(bytes, GDK_COLORSPACE_RGB, has_alpha, 8,
                                                  (int)width, (int)height, (int)rowstride);
  g_bytes_unref(bytes);
  if (l_pixbuf == nullptr) {
    throw Php::Exception("GdkPixbuf::new_from_bytes(): GDK created no pixbuf");
  }

  // Create the PHP-GTK object and set GTK object
  GdkPixbuf_ *pixbuf_ = new GdkPixbuf_();
  pixbuf_->set_instance(l_pixbuf);

  // Return PHP-GTK object
  return Php::Object("GdkPixbuf", pixbuf_);
}

Php::Value GdkPixbuf_::new_from_file_at_size(Php::Parameters &parameters) {
  std::string filename = parameters[0];

  int width = parameters[1];
  int height = parameters[2];

  // Create pixbuff
  GdkPixbuf *l_pixbuf = gdk_pixbuf_new_from_file_at_size(filename.c_str(), width, height, nullptr);

  // Create the PHP-GTK object and set GTK object
  GdkPixbuf_ *pixbuf_ = new GdkPixbuf_();
  pixbuf_->set_instance(l_pixbuf);

  // Return PHP-GTK object
  return Php::Object("GdkPixbuf", pixbuf_);
}

Php::Value GdkPixbuf_::new_from_file_at_scale(Php::Parameters &parameters) {
  std::string filename = parameters[0];

  int width = parameters[1];
  int height = parameters[2];
  gboolean preserve_aspect_ratio = parameters[3];

  // Create pixbuff
  GdkPixbuf *l_pixbuf = gdk_pixbuf_new_from_file_at_scale(filename.c_str(), width, height,
                                                          preserve_aspect_ratio, nullptr);

  // Create the PHP-GTK object and set GTK object
  GdkPixbuf_ *pixbuf_ = new GdkPixbuf_();
  pixbuf_->set_instance(l_pixbuf);

  // Return PHP-GTK object
  return Php::Object("GdkPixbuf", pixbuf_);
}

void GdkPixbuf_::set_data(Php::Parameters &parameters) {
  std::string s_key = parameters[0];
  gchar *key = (gchar *)s_key.c_str();

  std::string s_value = parameters[1];
  // Duplicate the string and store it
  gchar *value = g_strdup(s_value.c_str());

  // Store the duplicated string in the GObject; g_strdup() allocates with GLib, so g_free frees it
  g_object_set_data_full(G_OBJECT(instance), key, value, g_free);
}

Php::Value GdkPixbuf_::get_data(Php::Parameters &parameters) {
  std::string s_key = parameters[0];
  gchar *key = (gchar *)s_key.c_str();

  gpointer value = g_object_get_data(G_OBJECT(instance), key);

  if (value != nullptr) {
    // The string set_data() stored. Not "return {(char *)value}": a braced list makes a PHP array of it
    return Php::Value((const char *)value);
  }
  return nullptr;
}

Php::Value GdkPixbuf_::get_byte_length() {
  // Ensure the instance is not NULL
  if (instance == nullptr) {
    throw Php::Exception("GdkPixbuf instance is NULL");
  }

  // Get the byte length of the pixbuf
  gsize length = gdk_pixbuf_get_byte_length(instance);

  // Return the length as an unsigned integer
  return Php::Value((int64_t)length);
}

Php::Value GdkPixbuf_::get_file_info(Php::Parameters &parameters) {
  throw Php::Exception("Use PHP methods to get file info");

  // std::string filename = parameters[0];

  // int width = 0;
  // int height = 0;

  //    GdkPixbufFormat *format = gdk_pixbuf_get_file_info(filename.c_str(), &width, &height);

  //    // Create the PHP-GTK object and set GTK object
  // GdkPixbufFormat_ *pixbuf_format_ = new GdkPixbufFormat_();
  // pixbuf_format_->set_instance(format);

  //    // Cria o retorno
  //    Php::Value arr;
  //    arr["width"] = width;
  //    arr["height"] = height;
  //    arr["format"] = Php::Object("GdkPixbufFormat", pixbuf_format_);
  //    arr[0] = arr["width"];
  //    arr[1] = arr["height"];
  //    arr[3] = arr["format"];

  //    return arr;
}

Php::Value GdkPixbuf_::get_colorspace() {
  return gdk_pixbuf_get_colorspace(instance);
}

Php::Value GdkPixbuf_::get_n_channels() {
  return gdk_pixbuf_get_n_channels(instance);
}

Php::Value GdkPixbuf_::get_has_alpha() {
  return (bool)gdk_pixbuf_get_has_alpha(instance);
}

Php::Value GdkPixbuf_::get_pixels() {
  // The pixel bytes as a string, as new_from_bytes() takes them (rows of get_rowstride(), the last
  // one unpadded). It handed the pixel buffer to cobject_to_phpobject(), which read it as a GObject.
  // read_pixels(), not get_pixels(): no writable copy of a pixbuf made from bytes
  gsize length = gdk_pixbuf_get_byte_length(instance);
  // Php::Value takes the length as an int
  if (length > G_MAXINT) {
    throw Php::Exception("GdkPixbuf::get_pixels(): " + std::to_string(length) +
                         " bytes, more than a PHP string from here can hold");
  }
  return Php::Value((const char *)gdk_pixbuf_read_pixels(instance), (int)length);
}

Php::Value GdkPixbuf_::get_width() {
  return gdk_pixbuf_get_width(instance);
}

Php::Value GdkPixbuf_::get_height() {
  return gdk_pixbuf_get_height(instance);
}

Php::Value GdkPixbuf_::get_rowstride() {
  return gdk_pixbuf_get_rowstride(instance);
}

Php::Value GdkPixbuf_::get_option(Php::Parameters &parameters) {
  std::string option = parameters[0];

  return gdk_pixbuf_get_option(instance, option.c_str());
}

Php::Value GdkPixbuf_::save(Php::Parameters &parameters) {
  std::string filename = parameters[0];
  std::string type = parameters[1];

  bool ret = gdk_pixbuf_save(instance, filename.c_str(), type.c_str(), nullptr, NULL);

  return (bool)ret;
}

Php::Value GdkPixbuf_::get_from_drawable(Php::Parameters &parameters) {
  throw Php::Exception("GdkPixbuf_::get_from_drawable not implemented");
  // GdkPixbuf *screenshot;

  // [0] // Pixbuf para copiar
  // [1] // source
  // [2] // colormap
  // [3] // source_x
  // [4] // source_y
  // [5] // dest_x
  // [6] // dest_y
  // [7] // width
  // [8] // height

  // GdkWindow *drawable;
  // Php::Value object_drawable = parameters[0];
  // GdkWindow_ *phpgtk_drawable = (GdkWindow_ *)object_drawable.implementation();
  // drawable = GDK_WINDOW(phpgtk_drawable->get_instance());

  // int source_x = parameters[3];
  // int source_y = parameters[4];

  // int dest_x = parameters[5];
  // int dest_y = parameters[6];

  // int width = parameters[7];
  // int height = parameters[8];

  // screenshot = gdk_pixbuf_get_from_drawable (NULL, drawable, NULL, source_x, source_y, dest_x,
  // dest_y, width, height);

  // // Create the PHP-GTK object and set GTK object
  // GdkWindow_ *widget_ = new GdkWindow_();
  // widget_->set_instance((gpointer *)ret);
  // return Php::Object("GdkWindow", widget_);
  return 1;
}

/**
 * https://developer.gnome.org/gdk-pixbuf/stable/gdk-pixbuf-Scaling.html#gdk-pixbuf-scale-simple
 */
Php::Value GdkPixbuf_::scale_simple(Php::Parameters &parameters) {
  int width = parameters[0];
  int height = parameters[1];

  int int_type = (int)parameters[2];
  GdkInterpType type = (GdkInterpType)int_type;

  // Scale
  GdkPixbuf *l_pixbuf = gdk_pixbuf_scale_simple(GDK_PIXBUF(instance), width, height, type);

  // Create the PHP-GTK object and set GTK object
  GdkPixbuf_ *pixbuf_ = new GdkPixbuf_();
  pixbuf_->set_instance(l_pixbuf);

  // Return PHP-GTK object
  return Php::Object("GdkPixbuf", pixbuf_);
}