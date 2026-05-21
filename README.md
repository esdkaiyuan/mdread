# MDRead - Modern Markdown Editor

<div align="center">

![MDRead Logo](resources/icons/app_icon.png)

**A high-performance, native desktop Markdown editor with Office-like ribbon UI**

[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Qt Version](https://img.shields.io/badge/Qt-6.5+-green.svg)](https://www.qt.io/)
[![C++ Standard](https://img.shields.io/badge/C++-17-orange.svg)](https://isocpp.org/)
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-lightgrey.svg)]()

[English](#english) | [中文](#中文)

</div>

---

## English

### Overview

**MDRead** is a powerful, native desktop application for reading and editing Markdown files. Built with Qt 6 and C++17, it combines the familiarity of Office-style ribbon interface with modern Markdown editing capabilities.

### ✨ Key Features

- **📝 Full Markdown Support**
  - CommonMark + GitHub Flavored Markdown (GFM)
  - Math formulas (LaTeX/KaTeX rendering)
  - Mermaid diagrams (flowcharts, sequence diagrams, etc.)
  - Syntax highlighting for 100+ programming languages

- **🎨 Office-like Ribbon UI**
  - Familiar ribbon toolbar design (Home, Insert, View, Export, Tools)
  - Quick Access Toolbar for frequently used commands
  - Customizable themes and layouts

- **⚡ High Performance**
  - Native C++ implementation
  - Sub-100ms file opening
  - Smooth editing for documents with 100K+ lines
  - Efficient memory management

- **🔄 Live Preview**
  - Real-time HTML preview with synchronized scrolling
  - Multiple preview themes
  - Split-view and full-screen modes

- **📂 Project Management**
  - File tree navigation
  - Multi-tab editing
  - Document outline (Table of Contents)
  - Global search and replace

- **💾 Export Capabilities**
  - PDF export with custom styling
  - HTML export
  - DOCX export (via Pandoc integration)

- **🌍 Internationalization**
  - Full Chinese (简体中文) and English support
  - Extensible translation architecture

### 🚀 Getting Started

#### Prerequisites

- **Windows**: Windows 10 (1809) or later
- **macOS**: macOS 12 or later
- **Linux**: Ubuntu 22.04 or later

#### Installation

**Windows:**
```bash
# Download the installer from Releases page
MDRead-Setup-v1.0.0.exe
```

**macOS:**
```bash
# Download the DMG from Releases page
MDRead-v1.0.0.dmg
```

**Linux:**
```bash
# Download the AppImage from Releases page
MDRead-v1.0.0-x86_64.AppImage
chmod +x MDRead-v1.0.0-x86_64.AppImage
./MDRead-v1.0.0-x86_64.AppImage
```

### 🛠️ Building from Source

For detailed build instructions, see [BUILD_GUIDE.md](BUILD_GUIDE.md).

**Quick Build:**

```bash
# Clone the repository
git clone https://github.com/esdkaiyuan/mdread.git
cd mdread

# Install dependencies (using vcpkg)
vcpkg install

# Build
mkdir build && cd build
cmake ..
cmake --build . --config Release

# Run
./MDRead  # Linux/macOS
MDRead.exe  # Windows
```

### 📖 Documentation

- [Architecture Plan](MDRead_Architecture_Plan.md) - Detailed technical architecture
- [Build Guide](BUILD_GUIDE.md) - Complete build instructions
- [User Manual](docs/user_manual.md) - User guide (coming soon)
- [API Documentation](docs/api/index.html) - Developer API reference (coming soon)

### 🤝 Contributing

Contributions are welcome! Please feel free to submit a Pull Request.

1. Fork the repository
2. Create your feature branch (`git checkout -b feature/AmazingFeature`)
3. Commit your changes (`git commit -m 'Add some AmazingFeature'`)
4. Push to the branch (`git push origin feature/AmazingFeature`)
5. Open a Pull Request

### 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

### 🙏 Acknowledgments

- [Qt Framework](https://www.qt.io/) - Cross-platform UI framework
- [cmark-gfm](https://github.com/github/cmark-gfm) - Markdown parser
- [KaTeX](https://katex.org/) - Math rendering
- [Mermaid](https://mermaid-js.github.io/) - Diagram rendering
- [KSyntaxHighlighting](https://api.kde.org/frameworks/syntax-highlighting/html/) - Syntax highlighting

### 📧 Contact

- **Author**: esdkaiyuan
- **GitHub**: [@esdkaiyuan](https://github.com/esdkaiyuan)
- **Issues**: [GitHub Issues](https://github.com/esdkaiyuan/mdread/issues)

---

## 中文

### 概述

**MDRead** 是一款功能强大的原生桌面 Markdown 阅读和编辑应用程序。基于 Qt 6 和 C++17 构建，将熟悉的 Office 风格功能区界面与现代 Markdown 编辑功能完美结合。

### ✨ 主要特性

- **📝 完整 Markdown 支持**
  - CommonMark + GitHub 风格 Markdown (GFM)
  - 数学公式渲染（LaTeX/KaTeX）
  - Mermaid 图表（流程图、时序图等）
  - 100+ 种编程语言语法高亮

- **🎨 Office 风格功能区界面**
  - 熟悉的功能区工具栏设计（主页、插入、视图、导出、工具）
  - 快速访问工具栏
  - 可自定义主题和布局

- **⚡ 高性能**
  - 原生 C++ 实现
  - 文件打开速度小于 100ms
  - 流畅编辑 10 万行以上文档
  - 高效内存管理

- **🔄 实时预览**
  - 实时 HTML 预览，同步滚动
  - 多种预览主题
  - 分屏和全屏模式

- **📂 项目管理**
  - 文件树导航
  - 多标签页编辑
  - 文档大纲（目录）
  - 全局搜索和替换

- **💾 导出功能**
  - 自定义样式 PDF 导出
  - HTML 导出
  - DOCX 导出（通过 Pandoc 集成）

- **🌍 国际化**
  - 完整的简体中文和英文支持
  - 可扩展的翻译架构

### 🚀 快速开始

#### 系统要求

- **Windows**: Windows 10 (1809) 或更高版本
- **macOS**: macOS 12 或更高版本
- **Linux**: Ubuntu 22.04 或更高版本

#### 安装

**Windows:**
```bash
# 从 Releases 页面下载安装程序
MDRead-Setup-v1.0.0.exe
```

**macOS:**
```bash
# 从 Releases 页面下载 DMG
MDRead-v1.0.0.dmg
```

**Linux:**
```bash
# 从 Releases 页面下载 AppImage
MDRead-v1.0.0-x86_64.AppImage
chmod +x MDRead-v1.0.0-x86_64.AppImage
./MDRead-v1.0.0-x86_64.AppImage
```

### 🛠️ 从源码构建

详细构建说明请参见 [BUILD_GUIDE.md](BUILD_GUIDE.md)。

**快速构建：**

```bash
# 克隆仓库
git clone https://github.com/esdkaiyuan/mdread.git
cd mdread

# 安装依赖（使用 vcpkg）
vcpkg install

# 构建
mkdir build && cd build
cmake ..
cmake --build . --config Release

# 运行
./MDRead  # Linux/macOS
MDRead.exe  # Windows
```

### 📖 文档

- [架构计划](MDRead_Architecture_Plan.md) - 详细技术架构
- [构建指南](BUILD_GUIDE.md) - 完整构建说明
- [用户手册](docs/user_manual.md) - 用户指南（即将推出）
- [API 文档](docs/api/index.html) - 开发者 API 参考（即将推出）

### 🤝 贡献

欢迎贡献！请随时提交 Pull Request。

1. Fork 本仓库
2. 创建特性分支 (`git checkout -b feature/AmazingFeature`)
3. 提交更改 (`git commit -m 'Add some AmazingFeature'`)
4. 推送到分支 (`git push origin feature/AmazingFeature`)
5. 开启 Pull Request

### 📄 许可证

本项目采用 MIT 许可证 - 详见 [LICENSE](LICENSE) 文件。

### 🙏 致谢

- [Qt 框架](https://www.qt.io/) - 跨平台 UI 框架
- [cmark-gfm](https://github.com/github/cmark-gfm) - Markdown 解析器
- [KaTeX](https://katex.org/) - 数学公式渲染
- [Mermaid](https://mermaid-js.github.io/) - 图表渲染
- [KSyntaxHighlighting](https://api.kde.org/frameworks/syntax-highlighting/html/) - 语法高亮

### 📧 联系方式

- **作者**: esdkaiyuan
- **GitHub**: [@esdkaiyuan](https://github.com/esdkaiyuan)
- **问题反馈**: [GitHub Issues](https://github.com/esdkaiyuan/mdread/issues)

---

<div align="center">

**Made with ❤️ by esdkaiyuan**

⭐ Star this repository if you find it helpful!

</div>
