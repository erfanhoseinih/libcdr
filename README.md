# libcdr

**libcdr** is a lightweight, dependency-free C library for decoding and partially encoding CorelDRAW (CDR) files.

It provides a structured and extensible way to work with CDR documents, including access to document structure, pages, layers, and graphical objects.

---

## ✨ Features

* Decode CorelDRAW (CDR) files
* Partial support for encoding CDR structures
* Access to:

  * Document metadata
  * Pages and layers
  * Objects and their properties
* Dependency-free (no external libraries required)
* Designed for extensibility and low-level control
* Suitable for reverse engineering and custom tooling

---

## 📂 Project Structure

```
libcdr/
├── include/
├── src/
├── tests/
├── docs/
├── assets/
├── main.c
├── CMakeLists.txt
└── README.md
```

---

## ⚙️ Build

### Using CMake

```bash
mkdir build
cd build
cmake ..
make
```

### Using script

```bash
./compile.sh
```

---

## 🚀 Usage

```c
#include "cdr_types.h"

int main() {
    // Example usage (implementation in progress)
    return 0;
}
```

---

## 📊 Status

* Decoding: Stable
* Encoding: Partial / In Progress

---

## 🤝 Contributing

Contributions are welcome.

---

## ⚠️ Disclaimer

This project is not affiliated with Corel.

---

## 📜 License

MIT License (or specify your license)
