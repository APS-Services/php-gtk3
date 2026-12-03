# Table of contents

- [Automated build (GitHub Actions)](#automated-build-github-actions)
- [How to install PHP-GTK on Windows](#how-to-install-php-gtk-on-windows)
- [Running and packing](#running-and-packing)

# Automated build (GitHub Actions)

The extension is built on every push and pull request by
`.github/workflows/windows.yml` (runs on GitHub's Windows runners), once per
PHP release in its matrix, currently PHP 8.6 (VS18) and 8.5 (VS17); PHP 8.5 is the oldest supported. The artifact `php_gtk3-php<version>-nts-<vs>-x64` holds
`php_gtk3.dll`, its PDB, `gtk3.ini` and a `BUILD-INFO.txt` with the exact PHP,
PHP-CPP, WebView2 and GTK versions. Another release is a new matrix entry: version, the Visual Studio
it was built with, and the matching toolset.

The same build works locally with Visual Studio 2022, CMake and MSYS2 (UCRT64
with `mingw-w64-ucrt-x86_64-gtk3`, `-gtksourceview3`, `-glade` and `-pkgconf`,
as the workflow installs them):

```cmd
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
      -DPHP_DEVEL_DIR=C:\php-devel\php-8.5.13-devel-vs17-x64 ^
      -DPHPCPP_DIR=C:\php-dev\PHP-CPP ^
      -DMSYS2_PREFIX=C:\msys64\ucrt64 ^
      -DWEBVIEW2_SDK=C:\WebView2SDK
cmake --build build --config RelWithDebInfo
```

The toolset must not be newer than the one `php.exe` was built with: PHP
refuses to load a module "linked with 14.51, but the core is linked with
14.44". For PHP 8.5 (VS17, core linked with 14.44) that is the v143 toolset, which Visual Studio 2022 uses by default; on
Visual Studio 2026 add `-T v143`.

CMake applies `windows/phpcpp-msvc.patch` to the PHP-CPP checkout (the
`__vectorcall` calling convention the Zend engine uses on Windows x64, one
cast); upstream PHP-CPP does not compile with MSVC without it.

`PHP_DEVEL_DIR` is the unpacked *devel pack* of the PHP release you target
(`php-devel-pack-<version>-nts-Win32-vs17-x64.zip` from windows.php.net); it
provides the headers and `php8.lib`, so PHP itself no longer has to be compiled.
The result is `build\RelWithDebInfo\php_gtk3.dll`; the DLLs it needs at run
time are those of the MSYS2 environment, as listed under "Dependent libs".

# How to install PHP-GTK on Windows

1. You will need install [Visual C++ Redistributable](https://aka.ms/vs/17/release/vc_redist.x64.exe);

2. Download the last release for Windows of [PHP-GTK](https://github.com/scorninpc/php-gtk3/releases);

3. Extract it to root, to be like `C:\PHP-GTK\php.exe`;

4. Create your first PHP script on Desktop called `simple.php`;

   ```php
   <?php

   Gtk::init();

   $window = new \GtkWindow();
   $window->show_all();

   Gtk::main();
   ```

5. Open cmd.exe and run your script;

   ```bash
   C:\PHP-GTK\php.exe Desktop\simple.php
   ```

# Running and packing

1. PHP-GTK3 extension

   Copy `build\RelWithDebInfo\php_gtk3.dll` to `C:\php-dev\php-8.5.13-nts-Win32-vs17-x64\ext\php_gtk3.dll`

   Rename file `C:\php-dev\php-8.5.13-nts-Win32-vs17-x64\php.ini-development` to `C:\php-dev\php-8.5.13-nts-Win32-vs17-x64\php.ini`

   Edit `C:\php-dev\php-8.5.13-nts-Win32-vs17-x64\php.ini` adding on end of file `extension=gtk3`

2. Dependent libs

   Copy these files from `C:\msys64\ucrt64\bin` to the root directory of your `C:\php-dev\php-8.5.13-nts-Win32-vs17-x64` folder:

   ```
   libatk-1.0-0.dll
   libbrotlicommon.dll
   libbrotlidec.dll
   libbz2-1.dll
   libcairo-2.dll
   libcairo-gobject-2.dll
   libdatrie-1.dll
   libepoxy-0.dll
   libexpat-1.dll
   libffi-8.dll
   libfontconfig-1.dll
   libfreetype-6.dll
   libfribidi-0.dll
   libgcc_s_seh-1.dll
   libgdk-3-0.dll
   libgdk_pixbuf-2.0-0.dll
   libgio-2.0-0.dll
   libgladeui-2-13.dll
   libglib-2.0-0.dll
   libgmodule-2.0-0.dll
   libgobject-2.0-0.dll
   libgraphite2.dll
   libgtk-3-0.dll
   libgtksourceview-3.0-1.dll
   libharfbuzz-0.dll
   libiconv-2.dll
   libintl-8.dll
   liblzma-5.dll
   libpango-1.0-0.dll
   libpangocairo-1.0-0.dll
   libpangoft2-1.0-0.dll
   libpangowin32-1.0-0.dll
   libpcre2-8-0.dll
   libpixman-1-0.dll
   libpng16-16.dll
   libthai-0.dll
   libwinpthread-1.dll
   libxml2-2.dll
   zlib1.dll
   ```

   **For WebView2 support, also copy:**

   No additional DLLs needed! WebView2 uses the Microsoft Edge runtime already installed on Windows 10/11.

3. Fixing GTK icons and themes

   Copy these files from `C:\msys64\ucrt64\share` to the root directory of your `C:\php-dev\php-8.5.13-nts-Win32-vs17-x64\share` folder

   Open `cmd.exe` and go to folder ``C:\msys64\ucrt64\bin`

   Run command `gdk-pixbuf-query-loaders.exe --update-cache` to create a pixbuf cache

   Now copy `C:\msys64\ucrt64\lib\gdk-pixbuf-2.0` to `C:\php-dev\php-8.5.13-nts-Win32-vs17-x64\lib\`

4. Running

   Now you are able to run php with gtk extension. Open `cmd.exe` and try `C:\php-dev\php-8.5.13-nts-Win32-vs17-x64\php.exe -m`

   Create your first PHP script on Desktop called `simple.php`;

   ```
   <?php

   Gtk::init();

   $window = new \GtkWindow();
   $window->show_all();

   Gtk::main();
   ```

   And run `C:\php-dev\php-8.5.13-nts-Win32-vs17-x64\php.exe Desktop\simple.php`

5. Testing WebView (if compiled with WITH_WEBKIT)

   To test WebView2 functionality, create a file `webview-test.php`:

   ```php
   <?php

   Gtk::init();

   $window = new GtkWindow();
   $window->set_title("WebView2 Test");
   $window->set_default_size(800, 600);
   $window->connect("destroy", function() { Gtk::main_quit(); });

   // Create WebView - uses WebView2 on Windows automatically
   $webView = new GtkWebView();
   $webView->load_uri("https://www.example.com");

   $scrolled = new GtkScrolledWindow();
   $scrolled->add($webView);
   $window->add($scrolled);

   $window->show_all();
   Gtk::main();
   ```

   Run it with: `C:\php-dev\php-8.5.13-nts-Win32-vs17-x64\php.exe Desktop\webview-test.php`

   This will use Microsoft Edge WebView2 to display web content. No additional DLLs are needed as WebView2 uses the Edge browser already installed on Windows 10/11.

## WebView2 vs WebKit2GTK

When compiling with `WITH_WEBKIT` preprocessor directive on Windows:

- **WebView2** is used automatically (detected via `_WIN32`)
- Uses Microsoft Edge/Chromium engine (built into Windows 10/11)
- Lightweight - no large dependencies to bundle
- Same PHP API as WebKit2GTK on Linux/macOS

For more details, see `docs/webkit.md` and `docs/webview2-windows.md`.
