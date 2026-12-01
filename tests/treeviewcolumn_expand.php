<?php
/**
 * GtkTreeViewColumn::set_expand() and get_expand(): the column that expands takes the width a view
 * has beyond its columns, also with fixed sizing; without one, the last column takes it.
 *
 * Usage: php treeviewcolumn_expand.php    (needs a display on X11/Wayland, not on Windows)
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
$check = static function (bool $ok, string $what) use (&$failed): void {
    if (!$ok) {
        echo "BUG: {$what}\n";
        $failed = true;
    }
};

$store = new GtkListStore(GObject::TYPE_STRING, GObject::TYPE_STRING);
$store->append(['a', 'b']);
$view = new GtkTreeView();
$view->set_model($store);
$columns = [];
foreach (['Name', 'Last'] as $i => $title) {
    $column = new GtkTreeViewColumn($title, new GtkCellRendererText(), 'text', $i);
    $column->set_sizing(GtkTreeViewColumnSizing::FIXED);
    $column->set_fixed_width(100);
    $view->append_column($column);
    $columns[] = $column;
}

$check($columns[0]->get_expand() === false, 'a new column expands');
$columns[0]->set_expand(true);
$check($columns[0]->get_expand() === true, 'set_expand(true) is not read back');

$window = new GtkWindow();
$window->set_default_size(600, 100);
$window->add($view);
$window->show_all();
for ($until = microtime(true) + 1; microtime(true) < $until;) {
    while (Gtk::events_pending()) {
        Gtk::main_iteration();
    }
    usleep(10000);
}

$check($columns[0]->get_width() > 300, 'the expanding column did not take the extra width: ' . $columns[0]->get_width());
$check($columns[1]->get_width() === 100, 'the last column took width it was not given: ' . $columns[1]->get_width());

if ($failed) {
    exit(1);
}
echo "OK\n";
