<?php
/**
 * A method a php-gtk3 class does not have must throw PHP's Error, not crash.
 *
 * PHP-CPP handed out a stand-in function for any name: a static call such as
 * GdkPixbuf::nope() crashed PHP (the stand-in was not static and had no class,
 * and PHP's error for that read the class's name through a null pointer), an
 * instance call ended in an uncatchable fatal error, and is_callable() said
 * true for every name. Fixed in the PHP-CPP fork (APS-Services/PHP-CPP).
 *
 * Usage: php undefined_method.php    (needs a display on X11/Wayland, not on Windows)
 * Expected: exit status 0 and "OK" on stdout - no "BUG:" line, no crash.
 */
// Windows GTK needs no display server; X11/Wayland hosts do, and gtk_init()
// aborts the process rather than failing when it cannot open one
if (PHP_OS_FAMILY !== 'Windows'
    && getenv('DISPLAY') === false
    && getenv('WAYLAND_DISPLAY') === false
) {
    echo "SKIP: Gtk::init() needs a display\n";
    exit(0);
}

Gtk::init();

$failed = false;

function expect(string $label, $actual, $expected): void
{
    global $failed;
    if ($actual !== $expected) {
        echo "BUG: $label: got " . var_export($actual, true) . ', expected ' . var_export($expected, true) . "\n";
        $failed = true;
    }
}

function errorOf(callable $call): string
{
    try {
        $call();

        return 'no error';
    } catch (Error $e) {
        return $e->getMessage();
    }
}

$label = new GtkLabel('text');

expect('GdkPixbuf::nope()', errorOf(static fn () => GdkPixbuf::nope()), 'Call to undefined method GdkPixbuf::nope()');
expect('$label->nope()', errorOf(static fn () => $label->nope()), 'Call to undefined method GtkLabel::nope()');
expect('$label()', errorOf(static fn () => $label()), 'Object of type GtkLabel is not callable');
expect('is_callable("GdkPixbuf::nope")', is_callable('GdkPixbuf::nope'), false);
expect('is_callable([$label, "nope"])', is_callable([$label, 'nope']), false);
expect('is_callable($label)', is_callable($label), false);

// The methods a class does have are unchanged
expect('$label->get_text()', $label->get_text(), 'text');
expect('is_callable([$label, "get_text"])', is_callable([$label, 'get_text']), true);
expect('is_callable("GdkPixbuf::new_from_file")', is_callable('GdkPixbuf::new_from_file'), true);

// A class extended in PHP keeps its own magic methods
class MagicLabel extends GtkLabel
{
    public function __invoke()
    {
        return 'invoke';
    }

    public function __call($name, $arguments)
    {
        return 'call ' . $name;
    }

    public static function __callStatic($name, $arguments)
    {
        return 'callStatic ' . $name;
    }
}
$magic = new MagicLabel('magic');
expect('$magic()', $magic(), 'invoke');
expect('is_callable($magic)', is_callable($magic), true);
expect('$magic->nope()', $magic->nope(), 'call nope');
expect('MagicLabel::nope()', MagicLabel::nope(), 'callStatic nope');
expect('$magic->get_text()', $magic->get_text(), 'magic');

if ($failed) {
    exit(1);
}
echo "OK\n";
