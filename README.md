# SecurePDF

A C++ tool that runs `zathura` inside a `bwrap` sandbox so PDF files open with the target file mounted read-only (`--ro-bind`) and namespaces isolated.

## Requirements

- `bwrap`
- `zathura` and a PDF backend plugin (for example `zathura-pdf-mupdf` or `zathura-pdf-poppler`)
- A C++17 compiler (`g++` or `clang++`) and `make`

## Installation

```bash
make
sudo make install
