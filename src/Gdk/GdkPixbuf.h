
#ifndef _PHPGTK_GDKPIXBUF_H_
#define _PHPGTK_GDKPIXBUF_H_

#include <phpcpp.h>
#include <gtk/gtk.h>
#include <gdk/gdk.h>

#include "GdkPixbufFormat.h"
#include "GdkWindow.h"

/**
 * GdkPixbuf
 *
 * https://developer.gnome.org/gdk-pixbuf/stable/gdk-pixbuf-The-GdkPixbuf-Structure.html
 */
class GdkPixbuf_ : public Php::Base {
  /**
   * Publics
   */
 public:
  GdkPixbuf *instance{};

  /**
   *  C++ constructor and destructor
   */
  GdkPixbuf_();
  // PHP-CPP clones (clone $pixbuf) through the copy constructor: the copy takes a reference of its own
  GdkPixbuf_(const GdkPixbuf_ &other);
  // No assignment: a plain copy of the pointer would share one reference between two wrappers
  GdkPixbuf_ &operator=(const GdkPixbuf_ &) = delete;
  ~GdkPixbuf_();

  /**
   * Return original GdkPixbuf
   */
  GdkPixbuf *get_instance();

  /**
   * Set the original GdkPixbuf
   */
  void set_instance(GdkPixbuf *pased_pixbuf);

  /**
   * PHP Construct
   */
  void __construct(Php::Parameters &parameters);

  /**
   * Creates a new pixbuf by loading an image from a file.
   *
   * https://developer.gnome.org/gdk-pixbuf/stable/gdk-pixbuf-File-Loading.html#gdk-pixbuf-new-from-file
   */
  static Php::Value new_from_file(Php::Parameters &parameters);

  /**
   * Creates a new pixbuf from a GD image, as created by imagecreatefromstring()
   * and friends. The image is encoded to PNG by GD and read back through a
   * GdkPixbufLoader, so nothing is written to disk.
   */
  static Php::Value new_from_gd(Php::Parameters &parameters);

  /**
   * Creates a new pixbuf from raw pixels in a string: (string data, int colorspace, bool has_alpha,
   * int bits_per_sample, int width, int height, int rowstride), RGB(A), 8 bits per sample. The bytes
   * are copied.
   *
   * https://docs.gtk.org/gdk-pixbuf/ctor.Pixbuf.new_from_bytes.html
   */
  static Php::Value new_from_bytes(Php::Parameters &parameters);

  static Php::Value new_from_file_at_size(Php::Parameters &parameters);

  static Php::Value new_from_file_at_scale(Php::Parameters &parameters);

  static Php::Value get_file_info(Php::Parameters &parameters);

  Php::Value get_colorspace();

  Php::Value get_n_channels();

  Php::Value get_has_alpha();

  Php::Value get_pixels();

  Php::Value get_width();

  Php::Value get_height();

  Php::Value get_rowstride();

  Php::Value get_option(Php::Parameters &parameters);

  Php::Value save(Php::Parameters &parameters);

  Php::Value get_from_drawable(Php::Parameters &parameters);

  Php::Value scale_simple(Php::Parameters &parameters);

  Php::Value get_data(Php::Parameters &parameters);

  Php::Value get_byte_length();

  void set_data(Php::Parameters &parameters);
};

#endif