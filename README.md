# MarkdownVisualizer

A fast, keyboard-driven Markdown viewer built with Qt, following UNIX philosophy. Features a dual-pane interface with file explorer and live preview, supporting vim-like navigation and real-time file watching.

![MarkdownVisualizer](https://img.shields.io/badge/Qt-6%2F5-green)
![License](https://img.shields.io/badge/license-MIT-blue)
![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows%20%7C%20macOS-lightgrey)

## Features

### 🚀 **Fast & Lightweight**
- Instant file loading and rendering
- Minimal resource usage
- Real-time file watching with automatic reload

### ⌨️ **Keyboard-Driven Interface**
- **Vim-like Navigation**: `hjkl`, `gg`, `G`, `/`, `:` and more
- **Dual Search System**: 
  - Document search (`/` in preview): Search within Markdown content
  - File search (`/` in explorer): Filter files by name
- **Command Mode**: Enter commands with `:`
- **Navigation History**: Back/forward through files and locations

### 🎯 **Dual-Pane Interface**
- File explorer with smart directory prioritization
- Live Markdown preview with syntax highlighting
- Seamless switching between panes

### 📝 **Markdown Support**
- Full CommonMark support via markdown-it
- Syntax highlighting with highlight.js
- Custom dark theme (Atom One Dark)

## Installation

### Prerequisites

- **Qt6** or **Qt5** (Widgets, WebEngineWidgets)
- **CMake 3.16+**
- **C++17** compatible compiler
- **Python 3** (for help generation)

### Build from Source

```bash
# Clone the repository
git clone https://github.com/oriaj-nocrala/MarkdownVisualizer.git
cd MarkdownVisualizer

# Build the application
mkdir build && cd build
cmake ..
make

# Run the application
./MarkdownVisualizer [file.md|directory]
```

## Usage

### Basic Usage

```bash
# Open a specific Markdown file
./MarkdownVisualizer document.md

# Open a directory for browsing
./MarkdownVisualizer /path/to/markdown/files

# Open current directory
./MarkdownVisualizer .
```

### Keyboard Shortcuts

The application features comprehensive vim-like keyboard navigation. Key bindings include:

- **Navigation**: `h`, `j`, `k`, `l` - Move cursor/selection
- **Quick Jump**: `gg` - Go to top, `G` - Go to bottom
- **Search**: `/` - Enter search mode
- **Command**: `:` - Enter command mode
- **History**: Navigate back/forward through viewed files

> 💡 **Auto-Generated Help**: Press the help key (typically `F1` or `?`) to view the complete, up-to-date list of keyboard shortcuts. The help documentation is automatically generated from the source code to ensure accuracy.

## Architecture

### Core Components

- **MainWindow**: Central application managing dual-pane interface and navigation
- **DirectorySortProxyModel**: Custom file system sorting (directories first)
- **Qt WebEngine**: Markdown rendering with embedded CSS/JS resources
- **Auto-Generated Help**: Documentation extracted from source code comments

### File Structure

```
├── main.cpp                     # Application entry point
├── mainwindow.{h,cpp,ui}        # Main window and logic
├── directorysortproxymodel.{h,cpp} # File system sorting
├── generate_help.py             # Auto-generates help documentation
├── resources.qrc                # Embedded web assets
├── resources/                   # CSS/JS libraries
└── CMakeLists.txt              # Build configuration
```

## Development

### Adding Keyboard Shortcuts

When adding new keyboard shortcuts, use this format in your C++ code:

```cpp
// HELP: key1, key2 - Description of what the keys do
```

The help documentation will be automatically generated during build.

### Contributing

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'Add amazing feature'`)
4. Push to the branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request

## Philosophy

MarkdownVisualizer follows the **UNIX philosophy**:
- **Do one thing well**: Focus on Markdown viewing with excellent UX
- **Keyboard-driven**: Efficient navigation without mouse dependency
- **Fast and lightweight**: Minimal resource usage, instant response
- **Composable**: Works well as part of larger workflows

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Acknowledgments

- **markdown-it**: Fast Markdown parser
- **highlight.js**: Syntax highlighting
- **Qt Framework**: Cross-platform application framework
- **Atom One Dark**: Color scheme inspiration