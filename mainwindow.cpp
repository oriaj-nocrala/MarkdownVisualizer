#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QStyleHints>
#include <QApplication>
#include <QSettings>
#include <QCloseEvent>
#include <QKeyEvent>
#include <QDir>
#include <QTreeView>
#include <QSplitter>
#include <QFileSystemModel>
#include <QAction>
#include <QItemSelectionModel>
#include <QRegularExpression>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_fileWatcher(new QFileSystemWatcher(this))
    , m_promptLabel(new QLabel(this))
    , m_inputLineEdit(new QLineEdit(this))
    , m_fileSystemModel(new QFileSystemModel(this))
    , m_proxyModel(new DirectorySortProxyModel(this))
    , m_currentFileIndex(-1)
    , m_textAlignMode(AlignJustify)
    , m_zoomFactor(1.0)
    , m_inputMode(None)
{
    ui->setupUi(this);
    readSettings();
    connect(m_fileWatcher, &QFileSystemWatcher::fileChanged, this, &MainWindow::onFileChanged);

    m_promptLabel->setVisible(false);
    m_inputLineEdit->setVisible(false);
    ui->statusbar->addPermanentWidget(m_promptLabel);
    ui->statusbar->addPermanentWidget(m_inputLineEdit, 1);
    connect(m_inputLineEdit, &QLineEdit::returnPressed, this, &MainWindow::onInputFinished);

    // File System Explorer Setup
    m_proxyModel->setSourceModel(m_fileSystemModel);
    m_fileSystemModel->setNameFilters(QStringList() << "*.md");
    m_fileSystemModel->setNameFilterDisables(false);
    m_fileSystemModel->setFilter(QDir::AllDirs | QDir::Files | QDir::NoDot);
    ui->fileSystemView->setModel(m_proxyModel);
    ui->fileSystemView->setSortingEnabled(true);
    ui->fileSystemView->sortByColumn(0, Qt::AscendingOrder);
    ui->fileSystemView->setColumnHidden(1, true); // Hide size
    ui->fileSystemView->setColumnHidden(2, true); // Hide type
    ui->fileSystemView->setColumnHidden(3, true); // Hide date modified
    ui->fileSystemView->header()->setVisible(false);
    ui->fileSystemView->installEventFilter(this);
    ui->markdownWebView->installEventFilter(this);

    connect(ui->fileSystemView, &QTreeView::doubleClicked, this, &MainWindow::onFileSystemViewDoubleClicked);
    connect(ui->fileSystemView->selectionModel(), &QItemSelectionModel::currentChanged,
            this, &MainWindow::onFileSystemViewSelectionChanged);

    // Toggle action
    QAction *toggleAction = new QAction("Toggle File Explorer", this);
    toggleAction->setShortcut(QKeySequence("Ctrl+O"));
    addAction(toggleAction);
    connect(toggleAction, &QAction::triggered, this, &MainWindow::toggleFileSystemView);

    // Initial state: hide file explorer unless no file is opened
    if (m_currentFilePath.isEmpty()) {
        ui->fileSystemView->setVisible(true);
        setViewRoot(QDir::currentPath());
    } else {
        ui->fileSystemView->setVisible(false);
        setViewRoot(QFileInfo(m_currentFilePath).absolutePath());
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::loadFile(const QString &filePath, LoadReason reason)
{
    if (QFileInfo(filePath).isDir()) {
        return; // Do not load directories
    }

    if (reason != Preview) {
        if (reason != HistoryBack && reason != HistoryForward) {
            if (!m_currentFilePath.isEmpty())
                m_fileHistory.push(m_currentFilePath);
            m_fileFuture.clear();
        }

        m_currentFilePath = filePath;
        m_lastOfficialFilePath = filePath; // Update last official file
        setWindowTitle(QString("%1 - Markdown Visualizer").arg(QFileInfo(filePath).fileName()));

        if (reason == Initial || reason == Navigation) {
            QDir currentDir = QFileInfo(filePath).absoluteDir();
            m_siblingFiles = currentDir.entryList(QStringList() << "*.md", QDir::Files, QDir::Name);
            for(int i = 0; i < m_siblingFiles.size(); ++i) {
                m_siblingFiles[i] = currentDir.absoluteFilePath(m_siblingFiles[i]);
            }
            m_currentFileIndex = m_siblingFiles.indexOf(m_currentFilePath);
        }

        if (!m_fileWatcher->files().isEmpty()) {
            m_fileWatcher->removePaths(m_fileWatcher->files());
        }
        m_fileWatcher->addPath(m_currentFilePath);
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString errorMessage = QString("<h1>Error</h1><p>No se pudo abrir el archivo: %1</p>").arg(filePath);
        renderMarkdown(errorMessage);
        return;
    }

    QTextStream in(&file);
    QString markdownContent = in.readAll();
    file.close();

    renderMarkdown(markdownContent, QUrl::fromLocalFile(QFileInfo(filePath).absolutePath() + "/"));

    QString statusMessage;
    switch (reason) {
    case Initial:
        statusMessage = QString("Loaded \"%1\"").arg(QFileInfo(filePath).fileName());
        break;
    case Reload:
        statusMessage = QString("Reloaded \"%1\"").arg(QFileInfo(filePath).fileName());
        break;
    case Navigation:
        statusMessage = QString("Loaded \"%1\" (%2 of %3)").arg(QFileInfo(filePath).fileName()).arg(m_currentFileIndex + 1).arg(m_siblingFiles.size());
        break;
    case StyleChange:
        statusMessage = QString("Text align: %1").arg(m_textAlignMode == AlignJustify ? "justify" : (m_textAlignMode == AlignCenter ? "center" : "right"));
        break;
    case Preview:
        statusMessage = QString("Previewing \"%1\"").arg(QFileInfo(filePath).fileName());
        break;
    }
    ui->statusbar->showMessage(statusMessage, 2000);
}

void MainWindow::showHelp()
{
    setWindowTitle("Help - Markdown Visualizer");
    QFile helpFile(":/HELP.md");
    helpFile.open(QIODevice::ReadOnly | QIODevice::Text);
    QTextStream in(&helpFile);
    QString helpContent = in.readAll();
    helpFile.close();
    renderMarkdown(helpContent);
}

void MainWindow::renderMarkdown(const QString &markdownContent, const QUrl &baseUrl)
{
    const QString fontFamily = "font-family: -apple-system, BlinkMacSystemFont, \"Segoe UI\", Roboto, Helvetica, Arial, sans-serif, \"Apple Color Emoji\", \"Segoe UI Emoji\";";
    QString textAlign;
    QString listStyle;
    QString statusText;
    switch (m_textAlignMode) {
    case AlignCenter:
        textAlign = "text-align: center;";
        listStyle = "ul, ol { display: table; margin-left: auto; margin-right: auto; text-align: left; } ";
        statusText = "center";
        break;
    case AlignRight:
        textAlign = "text-align: right;";
        listStyle = "ul, ol { list-style-type: none; padding-left: 0; } "
                    "li { position: relative; padding-right: 2em; } "
                    "li::before { position: absolute; top: 0; right: 0; } "
                    "ul li::before { content: '•'; } "
                    "ol { counter-reset: item; } "
                    "ol li { counter-increment: item; } "
                    "ol li::before { content: counter(item) '.'; }";
        statusText = "right";
        break;
    case AlignJustify:
    default:
        textAlign = "text-align: justify;";
        listStyle = ""; // No special style needed
        statusText = "justify";
        break;
    }

    QString style;
    if (qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark) {
        style = "body { background-color: #2b2b2b; color: #f0f0f0; " + fontFamily + " " + textAlign + " } "
                + listStyle +
                "a { color: #8ab4f8; } "
                "img { max-width: 100%; height: auto; } "
                "pre, code { background-color: #3c3c3c; border-radius: 4px; padding: 2px 4px; } "
                "blockquote { border-left: 2px solid #888; padding-left: 10px; color: #aaa; } "
                "table { border-collapse: collapse; width: 100%; margin-top: 1em; margin-bottom: 1em; } "
                "th, td { border: 1px solid #555; padding: 8px; text-align: left; } "
                "th { background-color: #444; } "
                "::-webkit-scrollbar { width: 12px; } "
                "::-webkit-scrollbar-track { background: #2b2b2b; } "
                "::-webkit-scrollbar-thumb { background-color: #555; border-radius: 6px; border: 3px solid #2b2b2b; } "
                "::-webkit-scrollbar-thumb:hover { background-color: #777; }";
    } else {
        style = "body { " + fontFamily + " " + textAlign + " } "
                + listStyle +
                "a { color: #1a73e8; } "
                "img { max-width: 100%; height: auto; } "
                "pre, code { background-color: #f0f0f0; border-radius: 4px; padding: 2px 4px; } "
                "blockquote { border-left: 2px solid #ccc; padding-left: 10px; color: #666; } "
                "table { border-collapse: collapse; width: 100%; margin-top: 1em; margin-bottom: 1em; } "
                "th, td { border: 1px solid #ccc; padding: 8px; text-align: left; } "
                "th { background-color: #f0f0f0; }";
    }
    style += "h1, h2, h3, h4, h5, h6 { margin-top: 1.2em; margin-bottom: 0.6em; }";

    QString html = QString("<!DOCTYPE html><html><head>"
                           "<link rel=\"stylesheet\" href=\"qrc:/css/atom-one-dark.min.css\">"
                           "<style>%1</style>"
                           "</head><body><div id=\"content\"></div>"
                           "<textarea id=\"markdown-source\" style=\"display:none;\">%2</textarea>"
                           "<script src=\"qrc:/js/markdown-it.min.js\"></script>"
                           "<script src=\"qrc:/js/highlight.min.js\"></script>"
                           "<script>"
                           "   const md = window.markdownit({ html: true, linkify: true, typographer: true });"
                           "   const source = document.getElementById('markdown-source').value;"
                           "   const rendered = md.render(source);"
                           "   document.getElementById('content').innerHTML = rendered;"
                           "   hljs.highlightAll();"
                           "</script>"
                           "</body></html>").arg(style).arg(markdownContent);

    ui->markdownWebView->setHtml(html, baseUrl);
    ui->markdownWebView->setZoomFactor(m_zoomFactor);
}

void MainWindow::onFileChanged(const QString &path)
{
    loadFile(path, Reload);
}

void MainWindow::onFileSystemViewDoubleClicked(const QModelIndex &index)
{
    QModelIndex sourceIndex = m_proxyModel->mapToSource(index);
    QString path = m_fileSystemModel->filePath(sourceIndex);
    if (QFileInfo(path).isFile()) {
        loadFile(path, Initial);
        if (ui->fileSystemView->isVisible()) {
            toggleFileSystemView();
        }
    }
}

void MainWindow::onFileSystemViewSelectionChanged(const QModelIndex &current, const QModelIndex &previous)
{
    Q_UNUSED(previous);
    QModelIndex sourceIndex = m_proxyModel->mapToSource(current);
    QString path = m_fileSystemModel->filePath(sourceIndex);
    QFileInfo fileInfo(path);
    if (fileInfo.isFile() && fileInfo.suffix().toLower() == "md") {
        loadFile(path, Preview);
    }
}

void MainWindow::toggleFileSystemView()
{
    bool isVisible = ui->fileSystemView->isVisible();
    ui->fileSystemView->setVisible(!isVisible);
    if (!isVisible) {
        ui->fileSystemView->setFocus();
    } else {
        ui->markdownWebView->setFocus();
    }
}


void MainWindow::onInputFinished()
{
    QString text = m_inputLineEdit->text();
    InputMode currentMode = m_inputMode;

    m_inputMode = None;
    m_promptLabel->setVisible(false);
    m_inputLineEdit->setVisible(false);

    if (currentMode == Search) {
        m_currentSearchTerm = text;
        if (!m_currentSearchTerm.isEmpty()) {
            ui->markdownWebView->findText(m_currentSearchTerm);
        }
        ui->markdownWebView->setFocus();
    } else if (currentMode == Command) {
        executeCommand(text);
        ui->markdownWebView->setFocus();
    } else if (currentMode == FileSearch) {
        m_currentFileSearchTerm = text;
        if (!m_currentFileSearchTerm.isEmpty()) {
            // Apply filter to the proxy model for file search
            m_proxyModel->setFilterRegularExpression(QRegularExpression(QRegularExpression::escape(m_currentFileSearchTerm), QRegularExpression::CaseInsensitiveOption));
            
            // Select the first matching file if any
            QModelIndex firstMatch = m_proxyModel->index(0, 0, ui->fileSystemView->rootIndex());
            if (firstMatch.isValid()) {
                ui->fileSystemView->setCurrentIndex(firstMatch);
            }
        } else {
            // Clear filter if search term is empty
            m_proxyModel->setFilterRegularExpression(QRegularExpression());
        }
        ui->fileSystemView->setFocus();
    }
}

void MainWindow::executeCommand(const QString &command)
{
    QStringList parts = command.split(' ', Qt::SkipEmptyParts);
    if (parts.isEmpty()) {
        return;
    }
    const QString cmd = parts.first();
    if (cmd == "q" || cmd == "quit") {
        close();
    } else if ((cmd == "o" || cmd == "open") && parts.size() > 1) {
        loadFile(parts.at(1));
    } else {
        ui->statusbar->showMessage(QString("Unknown command: %1").arg(command), 3000);
    }
}

void MainWindow::setViewRoot(const QString &path, bool isHistoryNavigation)
{
    QString canonicalPath = QFileInfo(path).canonicalFilePath();
    if (canonicalPath.isEmpty()) return;

    if (!isHistoryNavigation) {
        QString currentPath = m_fileSystemModel->filePath(m_proxyModel->mapToSource(ui->fileSystemView->rootIndex()));
        if (!currentPath.isEmpty() && currentPath != canonicalPath) {
            m_history.push(currentPath);
            m_future.clear();
        }
    }

    QModelIndex sourceIndex = m_fileSystemModel->setRootPath(canonicalPath);
    ui->fileSystemView->setRootIndex(m_proxyModel->mapFromSource(sourceIndex));

    // Select the first item automatically
    QModelIndex firstItem = m_proxyModel->index(0, 0, ui->fileSystemView->rootIndex());
    if (firstItem.isValid()) {
        ui->fileSystemView->setCurrentIndex(firstItem);
    }
}

void MainWindow::enterInputMode(InputMode mode)
{
    m_inputMode = mode;
    m_promptLabel->setVisible(true);
    m_inputLineEdit->setVisible(true);
    if (mode == Search) {
        m_promptLabel->setText("/");
        m_inputLineEdit->setText(m_currentSearchTerm);
    } else if (mode == Command) {
        m_promptLabel->setText(":");
        m_inputLineEdit->clear();
    } else if (mode == FileSearch) {
        m_promptLabel->setText("/");
        m_inputLineEdit->setText(m_currentFileSearchTerm);
    }
    m_inputLineEdit->setFocus();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    writeSettings();
    QMainWindow::closeEvent(event);
}

void MainWindow::readSettings()
{
    QSettings settings("MyCompany", "MarkdownVisualizer");
    restoreGeometry(settings.value("geometry").toByteArray());
    restoreState(settings.value("windowState").toByteArray());
    m_zoomFactor = settings.value("zoomFactor", 1.0).toReal();
    m_textAlignMode = static_cast<TextAlignMode>(settings.value("textAlignMode", AlignJustify).toInt());
    ui->mainSplitter->restoreState(settings.value("mainSplitterState").toByteArray());
}

void MainWindow::writeSettings()
{
    QSettings settings("MyCompany", "MarkdownVisualizer");
    settings.setValue("geometry", saveGeometry());
    settings.setValue("windowState", saveState());
    settings.setValue("zoomFactor", m_zoomFactor);
    settings.setValue("textAlignMode", m_textAlignMode);
    settings.setValue("mainSplitterState", ui->mainSplitter->saveState());
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);
        
        // Handle global shortcuts for both file system view and web view
        if ((obj == ui->fileSystemView || obj == ui->markdownWebView) && keyEvent->key() == Qt::Key_Q) {
            close();
            return true; // Event handled
        }
    }
    
    if (obj == ui->fileSystemView && event->type() == QEvent::KeyPress) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);
        QModelIndex index = ui->fileSystemView->currentIndex();
        QModelIndex sourceIndex = m_proxyModel->mapToSource(index);

        if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
            if (index.isValid()) {
                QFileInfo fileInfo = m_fileSystemModel->fileInfo(sourceIndex);
                if (fileInfo.fileName() == "..") {
                    QDir parentDir(fileInfo.absolutePath());
                    parentDir.cdUp();
                    setViewRoot(parentDir.absolutePath());
                } else if (fileInfo.isDir()) {
                    setViewRoot(fileInfo.absoluteFilePath());
                } else {
                    onFileSystemViewDoubleClicked(index);
                }
            }
            return true; // Event handled
        }
        if (keyEvent->key() == Qt::Key_Escape) {
            if (!m_lastOfficialFilePath.isEmpty() && m_lastOfficialFilePath != m_currentFilePath) {
                loadFile(m_lastOfficialFilePath, Initial);
            }
            toggleFileSystemView();
            return true; // Event handled
        }
        if (keyEvent->key() == Qt::Key_Backspace) {
            if (keyEvent->modifiers() == Qt::ShiftModifier) { // Forward
                if (!m_future.isEmpty()) {
                    QString currentPath = m_fileSystemModel->filePath(m_proxyModel->mapToSource(ui->fileSystemView->rootIndex()));
                    m_history.push(currentPath);
                    setViewRoot(m_future.pop(), true);
                }
            } else { // Backward
                if (!m_history.isEmpty()) {
                    QString currentPath = m_fileSystemModel->filePath(m_proxyModel->mapToSource(ui->fileSystemView->rootIndex()));
                    m_future.push(currentPath);
                    setViewRoot(m_history.pop(), true);
                }
            }
            return true; // Event handled
        }
        if (keyEvent->key() == Qt::Key_Right) {
            QModelIndex sourceIndex = m_proxyModel->mapToSource(index);
            if (m_fileSystemModel->isDir(sourceIndex) && !ui->fileSystemView->isExpanded(index)) {
                ui->fileSystemView->expand(index);
            }
            return true; // Event handled
        }
        if (keyEvent->key() == Qt::Key_Left) {
            QModelIndex sourceIndex = m_proxyModel->mapToSource(index);
            if (m_fileSystemModel->isDir(sourceIndex) && ui->fileSystemView->isExpanded(index)) {
                ui->fileSystemView->collapse(index);
            } else {
                // Navigate up (same as backspace)
                if (!m_history.isEmpty()) {
                    QString currentPath = m_fileSystemModel->filePath(m_proxyModel->mapToSource(ui->fileSystemView->rootIndex()));
                    m_future.push(currentPath);
                    setViewRoot(m_history.pop(), true);
                }
            }
            return true; // Event handled
        }
        if (keyEvent->key() == Qt::Key_Slash) {
            enterInputMode(FileSearch);
            return true; // Event handled
        }
    }
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (m_inputMode != None) {
        if (event->key() == Qt::Key_Escape) {
            InputMode previousMode = m_inputMode;
            m_inputMode = None;
            m_promptLabel->setVisible(false);
            m_inputLineEdit->setVisible(false);
            
            if (previousMode == FileSearch) {
                // Clear file search filter and restore focus to file system view
                m_proxyModel->setFilterRegularExpression(QRegularExpression());
                ui->fileSystemView->setFocus();
            } else {
                ui->markdownWebView->findText(""); // Clear selection
                ui->markdownWebView->setFocus();
            }
        }
        return;
    }

    // HELP: Ctrl+O - Mostrar/Ocultar el explorador de archivos
    if (event->key() == Qt::Key_O && event->modifiers() == Qt::ControlModifier) {
        toggleFileSystemView();
        return;
    }

    // HELP: Tab - Cambiar el foco entre el explorador y la vista previa
    if (event->key() == Qt::Key_Tab) {
        if (ui->fileSystemView->hasFocus()) {
            ui->markdownWebView->setFocus();
        } else {
            ui->fileSystemView->setFocus();
        }
        return;
    }

    if (event->key() == Qt::Key_Backspace) {
        if (event->modifiers() == Qt::ShiftModifier) { // Forward
            if (!m_fileFuture.isEmpty()) {
                m_fileHistory.push(m_currentFilePath);
                loadFile(m_fileFuture.pop(), HistoryForward);
            }
        } else { // Backward
            if (!m_fileHistory.isEmpty()) {
                m_fileFuture.push(m_currentFilePath);
                loadFile(m_fileHistory.pop(), HistoryBack);
            }
        }
        return;
    }

    switch (event->key()) {
    // HELP: q, Escape - Salir de la aplicación
    case Qt::Key_Q:
        if (event->modifiers() == Qt::NoModifier) {
            close();
        }
        break;
    case Qt::Key_Escape:
        close();
        break;
    // HELP: → - Abrir el siguiente archivo en la carpeta
    case Qt::Key_Right:
        findAndLoadNextFile(1);
        break;
    // HELP: ← - Abrir el archivo anterior en la carpeta
    case Qt::Key_Left:
        findAndLoadNextFile(-1);
        break;
    // HELP: j - Desplazarse hacia abajo
    case Qt::Key_J:
        ui->markdownWebView->page()->runJavaScript("window.scrollBy(0, 50);");
        break;
    // HELP: k - Desplazarse hacia arriba
    case Qt::Key_K:
        ui->markdownWebView->page()->runJavaScript("window.scrollBy(0, -50);");
        break;
    // HELP: l - Desplazarse hacia la derecha
    case Qt::Key_L:
        ui->markdownWebView->page()->runJavaScript("window.scrollBy(50, 0);");
        break;
    // HELP: h - Desplazarse hacia la izquierda
    case Qt::Key_H:
        ui->markdownWebView->page()->runJavaScript("window.scrollBy(-50, 0);");
        break;
    // HELP: f - Activar/Desactivar el modo de pantalla completa
    case Qt::Key_F:
        if (isFullScreen()) {
            showNormal();
        } else {
            showFullScreen();
        }
        break;
    // HELP: a - Cambiar la alineación del texto
    case Qt::Key_A:
        m_textAlignMode = static_cast<TextAlignMode>((m_textAlignMode + 1) % 3);
        if (m_currentFilePath.isEmpty()) {
            showHelp();
        }
        else {
            loadFile(m_currentFilePath, StyleChange);
        }
        break;
    // HELP: g, G - Saltar al principio/final del documento
    case Qt::Key_G:
        if (event->modifiers() & Qt::ShiftModifier) {
            ui->markdownWebView->page()->runJavaScript("window.scrollTo(0, document.body.scrollHeight);");
        } else {
            ui->markdownWebView->page()->runJavaScript("window.scrollTo(0, 0);");
        }
        break;
    // HELP: +, - - Aumentar/Disminuir el zoom del texto
    case Qt::Key_Plus:
        m_zoomFactor += 0.1;
        ui->markdownWebView->setZoomFactor(m_zoomFactor);
        ui->statusbar->showMessage(QString("Zoom: %1%").arg(m_zoomFactor * 100), 2000);
        break;
    case Qt::Key_Minus:
        m_zoomFactor -= 0.1;
        ui->markdownWebView->setZoomFactor(m_zoomFactor);
        ui->statusbar->showMessage(QString("Zoom: %1%").arg(m_zoomFactor * 100), 2000);
        break;
    // HELP: 0 - Restablecer el zoom al 100%
    case Qt::Key_0:
        m_zoomFactor = 1.0;
        ui->markdownWebView->setZoomFactor(m_zoomFactor);
        ui->statusbar->showMessage(QString("Zoom: 100%"), 2000);
        break;
    // HELP: / - Entrar en modo de búsqueda
    case Qt::Key_Slash:
        enterInputMode(Search);
        break;
    // HELP: : - Entrar en modo de comando
    case Qt::Key_Colon:
        enterInputMode(Command);
        break;
    // HELP: n, N - Buscar siguiente/anterior ocurrencia
    case Qt::Key_N:
        if (ui->fileSystemView->hasFocus() && !m_currentFileSearchTerm.isEmpty()) {
            // File search navigation
            QModelIndex currentIndex = ui->fileSystemView->currentIndex();
            int currentRow = currentIndex.row();
            int totalRows = m_proxyModel->rowCount(ui->fileSystemView->rootIndex());
            
            if (event->modifiers() & Qt::ShiftModifier) {
                // Previous match (N)
                int newRow = (currentRow - 1 + totalRows) % totalRows;
                QModelIndex newIndex = m_proxyModel->index(newRow, 0, ui->fileSystemView->rootIndex());
                if (newIndex.isValid()) {
                    ui->fileSystemView->setCurrentIndex(newIndex);
                }
            } else {
                // Next match (n)
                int newRow = (currentRow + 1) % totalRows;
                QModelIndex newIndex = m_proxyModel->index(newRow, 0, ui->fileSystemView->rootIndex());
                if (newIndex.isValid()) {
                    ui->fileSystemView->setCurrentIndex(newIndex);
                }
            }
        } else if (!m_currentSearchTerm.isEmpty()) {
            // Document search navigation
            if (event->modifiers() & Qt::ShiftModifier) {
                ui->markdownWebView->findText(m_currentSearchTerm, QWebEnginePage::FindBackward);
            } else {
                ui->markdownWebView->findText(m_currentSearchTerm);
            }
        }
        break;
    default:
        QMainWindow::keyPressEvent(event);
    }
}

void MainWindow::findAndLoadNextFile(int offset)
{
    if (m_siblingFiles.isEmpty()) {
        return;
    }
    m_currentFileIndex = (m_currentFileIndex + offset + m_siblingFiles.size()) % m_siblingFiles.size();
    loadFile(m_siblingFiles.at(m_currentFileIndex), Navigation);
}
