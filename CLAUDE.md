# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

MarkdownVisualizer is a Qt-based desktop application that provides a fast, keyboard-driven Markdown viewer following UNIX philosophy. It features a dual-pane interface with a file explorer and live preview, supporting vim-like navigation and real-time file watching.

## Build System & Commands

This project uses CMake with Qt6/Qt5 compatibility:

```bash
# Build the application
mkdir -p build && cd build
cmake ..
make

# Run the application
./MarkdownVisualizer [file.md|directory]

# Generate help documentation (automatically done during build)
./generate_help.py
```

The build process automatically:
- Generates `HELP.md` from source code comments via `generate_help.py`
- Handles Qt MOC (Meta-Object Compiler) for signals/slots
- Manages resource compilation for CSS/JS assets

## Architecture

### Core Components

- **MainWindow** (`mainwindow.h/cpp`): Central application class managing:
  - Dual-pane interface (file explorer + web view)
  - Keyboard event handling and vim-like navigation
  - File watching and auto-reload functionality
  - Search and command modes
  - History management (both navigation and file history)

- **DirectorySortProxyModel** (`directorysortproxymodel.h/cpp`): Custom sorting for the file explorer that prioritizes directories over files

- **Qt WebEngine Integration**: Uses QWebEngineView for Markdown rendering with:
  - JavaScript libraries: markdown-it.min.js, highlight.min.js
  - CSS styling: atom-one-dark.min.css
  - Custom HTML template generation

### Key Features

- **Keyboard-Driven Interface**: Full vim-like navigation (hjkl, gg, G, /, :, etc.)
- **Live File Watching**: Automatic reload when Markdown files change
- **Command/Search Modes**: Enter commands with `:` or search with `/` (works in both document and file explorer)
- **Navigation History**: Back/forward navigation through files and locations
- **Auto-Generated Help**: Help content extracted from source code comments
- **Dual Search System**: 
  - Document search (`/` in web view): Searches text content within the current Markdown document
  - File search (`/` in file explorer): Filters files by name in the current directory

### File Structure

```
├── main.cpp                     # Application entry point with CLI parsing
├── mainwindow.{h,cpp,ui}        # Main application window and logic
├── directorysortproxymodel.{h,cpp} # Custom file system sorting
├── generate_help.py             # Python script to auto-generate help
├── resources.qrc                # Qt resource file for CSS/JS assets
├── resources/                   # Static web assets
│   ├── css/atom-one-dark.min.css
│   └── js/{markdown-it,highlight}.min.js
└── CMakeLists.txt              # Build configuration
```

### Development Patterns

- **Settings Management**: Uses QSettings for persistent configuration (window geometry, zoom, etc.)
- **Event Filtering**: Custom event handling for keyboard shortcuts across widgets
- **Model/View Architecture**: File system browsing via QFileSystemModel with custom proxy supporting file search filtering
- **Resource Management**: CSS/JS assets embedded via Qt resource system

### Help Documentation System

The application uses a unique auto-documentation system:
- Help content is extracted from `// HELP: <keys> - <description>` comments in source code
- `generate_help.py` parses the C++ source and generates `HELP.md`
- This ensures help documentation stays synchronized with actual keybindings

When adding new keyboard shortcuts, use the format:
```cpp
// HELP: key1, key2 - Description of what the keys do
```

### Dependencies

- Qt6 or Qt5 (Widgets, WebEngineWidgets)
- C++17 standard
- Python 3 (for help generation)
- CMake 3.16+