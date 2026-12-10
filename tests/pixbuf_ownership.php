<?php
/**
 * A GdkPixbuf wrapper owns exactly one reference to its pixbuf and drops it when PHP frees the wrapper.
 *
 * The wrapper's destructor used to do nothing, so every pixbuf PHP made (new_from_file, scale_simple,
 * new_from_bytes, ...) stayed in memory for good: an application that renders images over and over (the
 * POS's PDF viewer renders a page per click) grew without end. Now the destructor unrefs, and the getters,
 * where GTK only lends the pixbuf, take a reference of their own first. Without that the second line
 * below would free the window's icon while the window still uses it.
 *
 * Usage:    php -n -dextension=gtk3 pixbuf_ownership.php
 * Expected: exit status 0 and "OK" on stdout, no "BUG:" line, no crash.
 */
Gtk::init();
$failed = false;

/** A 4x3 opaque red pixbuf of its own */
function redPixbuf(): GdkPixbuf
{
    return GdkPixbuf::new_from_bytes(str_repeat("\xff\x00\x00", 12), GdkColorspace::RGB, false, 8, 4, 3, 12);
}

// The window keeps its own reference: the icon outlives the PHP object it was set from
$window = new GtkWindow();
$pixbuf = redPixbuf();
$window->set_icon($pixbuf);
unset($pixbuf);
gc_collect_cycles();

// Lent by GTK: each wrapper takes and drops a reference of its own, the window's stays
for ($i = 0; $i < 3; $i++) {
    $lent = $window->get_icon();
    if ($lent->get_width() !== 4 || $lent->get_height() !== 3) {
        echo "BUG: the window's icon is {$lent->get_width()}x{$lent->get_height()} in round $i\n";
        $failed = true;
    }
    unset($lent);
    gc_collect_cycles();
}

// A pixbuf PHP made and the scaled copy of it, dropped in either order, many times: freed, no double free
for ($i = 0; $i < 200; $i++) {
    $pixbuf = redPixbuf();
    $scaled = $pixbuf->scale_simple(8, 6, GdkInterpType::NEAREST);
    $image = GtkImage::new_from_pixbuf($scaled);
    unset($pixbuf, $scaled);
    $image->set_from_pixbuf(redPixbuf());
    unset($image);
}

// A clone holds a reference of its own: the original and the clone freed one after the other, no double free
for ($i = 0; $i < 50; $i++) {
    $pixbuf = redPixbuf();
    $copy = clone $pixbuf;
    unset($pixbuf);
    gc_collect_cycles();
    if ($copy->get_width() !== 4) {
        echo "BUG: the clone lost its pixbuf with the original\n";
        $failed = true;
        break;
    }
    unset($copy);
}

// set_data() keeps a copy of the string and frees it with GLib when the pixbuf goes
$pixbuf = redPixbuf();
$pixbuf->set_data('page', '7');
if ($pixbuf->get_data('page') !== '7') {
    echo "BUG: set_data() then get_data() gave " . var_export($pixbuf->get_data('page'), true) . "\n";
    $failed = true;
}
unset($pixbuf);

$lent = $window->get_icon();
if ($lent->get_width() !== 4) {
    echo "BUG: the window's icon changed after the wrappers were freed\n";
    $failed = true;
}
unset($lent);
$window->destroy();

if ($failed) {
    exit(1);
}
echo "OK\n";
