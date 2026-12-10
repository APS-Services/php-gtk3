<?php
/**
 * GdkPixbuf::new_from_bytes() must turn raw RGB(A) pixels from a PHP string into a pixbuf, honour the
 * rowstride (padding at each row's end), and refuse data that is too short or not RGB with 8 bits
 * per sample with an exception instead of a GLib critical and a NULL pixbuf.
 *
 * The pixels are read back through GDK's own BMP saver, so the test needs neither gd nor a display.
 *
 * Usage:    php -n -dextension=gtk3 pixbuf_from_bytes.php
 * Expected: exit status 0 and "OK" on stdout, no "BUG:" line.
 */
$failed = false;

/**
 * The pixels of a pixbuf as [y][x] => 0xRRGGBB, through GDK's BMP saver (24 bits, rows bottom-up,
 * each padded to 4 bytes).
 *
 * @return array<int, array<int, int>>
 */
function pixelsOf(GdkPixbuf $pixbuf): array
{
    // No extension needed: save() is told the type, and tempnam()'s own file is the one removed
    $file = tempnam(sys_get_temp_dir(), 'pixbuf');
    $saved = $pixbuf->save($file, 'bmp');
    $bmp = file_get_contents($file);
    unlink($file);
    if ($saved !== true || $bmp === false || $bmp === '') {
        echo "BUG: the pixbuf could not be saved as BMP\n";
        exit(1);
    }

    $head = unpack('Voffset', $bmp, 10) + unpack('Vwidth/lheight/vplanes/vbpp', $bmp, 18);
    if ($head['bpp'] !== 24) {
        echo "BUG: GDK saved a {$head['bpp']}-bit BMP, the test reads 24-bit ones\n";
        exit(1);
    }
    $height = abs($head['height']);
    $stride = intdiv($head['width'] * 3 + 3, 4) * 4;
    $pixels = [];
    for ($y = 0; $y < $height; $y++) {
        $row = $head['offset'] + ($head['height'] > 0 ? $height - 1 - $y : $y) * $stride;
        for ($x = 0; $x < $head['width']; $x++) {
            [, $b, $g, $r] = unpack('C3', $bmp, $row + $x * 3);
            $pixels[$y][$x] = $r << 16 | $g << 8 | $b;
        }
    }

    return $pixels;
}

/**
 * Raw pixels for new_from_bytes(): rows of 0xRRGGBB, each followed by $pad bytes that must not show
 *
 * @param array<int, array<int, int>> $rows
 */
function rawPixels(array $rows, bool $alpha, int $pad): string
{
    $data = '';
    foreach ($rows as $row) {
        foreach ($row as $colour) {
            $data .= chr($colour >> 16) . chr($colour >> 8 & 0xff) . chr($colour & 0xff) . ($alpha ? "\xff" : '');
        }
        $data .= str_repeat("\x7f", $pad);
    }

    return $data;
}

$rows = [
    [0xff0000, 0x00ff00, 0x0000ff],
    [0xffffff, 0x123456, 0x000000],
];

// RGB with 3 bytes of padding per row (9 bytes of pixels in a rowstride of 12), and RGBA without
foreach ([[false, 3, 12], [true, 0, 12]] as [$alpha, $pad, $rowstride]) {
    $data = rawPixels($rows, $alpha, $pad);
    $pixbuf = GdkPixbuf::new_from_bytes($data, GdkColorspace::RGB, $alpha, 8, 3, 2, $rowstride);
    $label = $alpha ? 'RGBA' : 'RGB';
    // get_pixels() gives the bytes back, up to the end of the last row's pixels (GDK's byte length)
    $expected = substr($data, 0, $rowstride + 3 * ($alpha ? 4 : 3));
    if ($pixbuf instanceof GdkPixbuf && $pixbuf->get_byte_length() !== strlen($expected)) {
        echo "BUG: $label: get_byte_length() gave " . var_export($pixbuf->get_byte_length(), true) . ', expected ' . strlen($expected) . "\n";
        $failed = true;
    }
    if (!$pixbuf instanceof GdkPixbuf || $pixbuf->get_pixels() !== $expected) {
        echo "BUG: $label: get_pixels() gave " . ($pixbuf instanceof GdkPixbuf ? bin2hex((string) $pixbuf->get_pixels()) : 'no pixbuf') . ', expected ' . bin2hex($expected) . "\n";
        $failed = true;
    }
    if (!$pixbuf instanceof GdkPixbuf) {
        echo "BUG: $label: new_from_bytes() returned " . get_debug_type($pixbuf) . "\n";
        exit(1);
    }
    if ($pixbuf->get_width() !== 3 || $pixbuf->get_height() !== 2 || $pixbuf->get_has_alpha() !== $alpha || $pixbuf->get_rowstride() !== $rowstride) {
        printf("BUG: %s: %dx%d, alpha %s, rowstride %d\n", $label, $pixbuf->get_width(), $pixbuf->get_height(), var_export($pixbuf->get_has_alpha(), true), $pixbuf->get_rowstride());
        $failed = true;
    }
    if (pixelsOf($pixbuf) !== $rows) {
        echo "BUG: $label: the pixels came back changed: " . json_encode(pixelsOf($pixbuf)) . "\n";
        $failed = true;
    }
}

// The last row needs no padding: 2 rows of 9 bytes in a rowstride of 12 are 21 bytes, not 24
$pixbuf = GdkPixbuf::new_from_bytes(substr(rawPixels($rows, false, 3), 0, 21), GdkColorspace::RGB, false, 8, 3, 2, 12);
if (pixelsOf($pixbuf) !== $rows) {
    echo "BUG: data without padding after the last row was read wrong\n";
    $failed = true;
}

// The PHP string may go away: the pixbuf has its own copy
$data = rawPixels($rows, false, 0);
$pixbuf = GdkPixbuf::new_from_bytes($data, GdkColorspace::RGB, false, 8, 3, 2, 9);
$data = str_repeat("\0", strlen($data));
unset($data);
if (pixelsOf($pixbuf) !== $rows) {
    echo "BUG: the pixbuf changed with the PHP string it was made from\n";
    $failed = true;
}

$refused = [
    'data one byte short'    => [substr(rawPixels($rows, false, 0), 1), GdkColorspace::RGB, false, 8, 3, 2, 9],
    'rowstride below a row'  => [rawPixels($rows, false, 0), GdkColorspace::RGB, false, 8, 3, 2, 8],
    'no width'               => ['', GdkColorspace::RGB, false, 8, 0, 2, 9],
    '16 bits per sample'     => [rawPixels($rows, false, 0), GdkColorspace::RGB, false, 16, 3, 2, 9],
    'data not a string'      => [[1, 2, 3], GdkColorspace::RGB, false, 8, 1, 1, 3],
    'parameters missing'     => [rawPixels($rows, false, 0), GdkColorspace::RGB, false, 8, 3, 2],
];
foreach ($refused as $case => $arguments) {
    try {
        GdkPixbuf::new_from_bytes(...$arguments);
        echo "BUG: $case was accepted\n";
        $failed = true;
    } catch (Exception $e) {
        // expected
    }
}

if ($failed) {
    exit(1);
}
echo "OK\n";
