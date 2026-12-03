<?php
/**
 * GtkMessageDialog shows the PHP text as it is: a "%" in it is no printf format.
 *
 * new GtkMessageDialog(), new_with_markup(), format_secondary_text() and
 * format_secondary_markup() passed the PHP string to GTK as the printf format,
 * so "50 %% Rabatt" showed as "50 % Rabatt", a "%s" took a stray argument (the
 * constructor's was the flags parameter) and a "%n" could crash the process.
 * The constructor also read its arguments past the end when some were left out.
 *
 * Usage: php message_dialog_text.php    (needs a display on X11/Wayland, not on Windows)
 * Expected: exit status 0 and "OK" on stdout - no "BUG:" line, no crash.
 */
if (PHP_OS_FAMILY !== 'Windows'
    && getenv('DISPLAY') === false
    && getenv('WAYLAND_DISPLAY') === false
) {
    echo "SKIP: Gtk::init() needs a display\n";
    exit(0);
}

Gtk::init();

$failed = false;
$check = static function (mixed $got, mixed $expected, string $what) use (&$failed): void {
    if ($got !== $expected) {
        echo "BUG: {$what}: got " . var_export($got, true) . ', expected ' . var_export($expected, true) . "\n";
        $failed = true;
    }
};

$text = '50 %% Rabatt, %s und %d';

$dialog = new GtkMessageDialog(null, GtkDialogFlags::MODAL, GtkMessageType::INFO, GtkButtonsType::OK, $text);
$check($dialog->get_property('text'), $text, 'constructor text');
$dialog->format_secondary_text($text);
$check($dialog->get_property('secondary-text'), $text, 'format_secondary_text()');
$dialog->format_secondary_markup('<i>' . $text . '</i>');
$check($dialog->get_property('secondary-text'), '<i>' . $text . '</i>', 'format_secondary_markup()');
$check($dialog->get_property('secondary-use-markup'), true, 'format_secondary_markup() uses markup');
$dialog->destroy();

$markup = '<b>' . $text . '</b> &amp;';
$dialog = GtkMessageDialog::new_with_markup(null, GtkDialogFlags::MODAL, GtkMessageType::INFO, GtkButtonsType::OK, $markup);
$check($dialog->get_property('text'), $markup, 'new_with_markup() text');
$check($dialog->get_property('use-markup'), true, 'new_with_markup() uses markup');
$dialog->destroy();

// Arguments left out are null: no parent, no flags, INFO, no buttons, no text
$dialog = new GtkMessageDialog();
$check($dialog->get_property('text'), '', 'constructor without arguments');
$check($dialog->get_property('message-type'), GtkMessageType::INFO, 'constructor without arguments: type');
$dialog->destroy();

echo $failed ? "FAILED\n" : "OK\n";
exit($failed ? 1 : 0);
