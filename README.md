# 🖥️ Source to HTML Converter -- s2html

**Author:** VINODH KUMAR J\
**Project Name:** s2html -- Convert C Source Code to HTML with Syntax
Highlighting

------------------------------------------------------------------------

## 🗂️ Project Overview

**s2html** is a C-based utility that converts C source code into **HTML
format with syntax highlighting**.\
It helps developers view their code in a clean, readable, and
color-coded HTML page.

------------------------------------------------------------------------

## ✅ Features

-   Converts `.c` source files into **HTML** output.\
-   Adds **syntax highlighting** for:
    -   Keywords\
    -   Strings\
    -   Comments\
    -   Numbers\
-   Adds **line numbers** to improve readability.\
-   Lightweight and command-line based.

------------------------------------------------------------------------

## 📁 File Structure

    .
    ├── s2html_main.c    # Entry point, handles arguments
    ├── s2html_conv.c    # Conversion logic from C → HTML
    ├── s2html_conv.h
    ├── s2html_event.c   # Syntax highlighting event handling
    ├── s2html_event.h
    ├── Makefile         # Build automation

------------------------------------------------------------------------

## ⚙️ Build Instructions

You can build the project using `make`:

``` bash
make
```

This will generate an executable named `a.out`.

To clean up build files:

``` bash
make clean
```

Or compile manually with:

``` bash
gcc s2html_main.c s2html_conv.c s2html_event.c -o s2html
```

------------------------------------------------------------------------

## 🚀 Usage

### Convert C Source File to HTML

``` bash
./s2html input.c > output.html
```

### Example

``` bash
./s2html hello.c > hello.html
```

Then open `hello.html` in your browser.

------------------------------------------------------------------------

## 📌 Notes

-   Input should be a **valid C source file**.\
-   The tool generates **raw HTML**, so you can add custom CSS for
    styling.\
-   Standard **ANSI C** is supported.

------------------------------------------------------------------------

## ✍️ Author

**VINODH KUMAR J**\
*Project: s2html -- Source to HTML Converter*

------------------------------------------------------------------------

## 📜 License

MIT License -- Free to use, modify, and distribute.
