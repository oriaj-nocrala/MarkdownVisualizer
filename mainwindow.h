#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QWebEngineView>
#include <QFileSystemWatcher>
#include <QLineEdit>
#include <QLabel>
#include <QFileSystemModel>
#include <QStack>
#include "directorysortproxymodel.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    enum LoadReason { Initial, Reload, Navigation, StyleChange, Preview, HistoryBack, HistoryForward };
    enum TextAlignMode { AlignJustify, AlignCenter, AlignRight };
    enum InputMode { None, Search, Command, FileSearch };
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void loadFile(const QString &filePath, LoadReason reason = Initial);
    void showHelp();

protected:
    void closeEvent(QCloseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void onFileChanged(const QString &path);
    void onInputFinished();
    void onFileSystemViewDoubleClicked(const QModelIndex &index);
    void onFileSystemViewSelectionChanged(const QModelIndex &current, const QModelIndex &previous);
    void toggleFileSystemView();


private:
    void findAndLoadNextFile(int offset);
    void renderMarkdown(const QString &markdownContent, const QUrl &baseUrl = QUrl());
    void enterInputMode(InputMode mode);
    void executeCommand(const QString &command);
    void setViewRoot(const QString &path, bool isHistoryNavigation = false);
    void readSettings();
    void writeSettings();
    Ui::MainWindow *ui;
    QFileSystemWatcher *m_fileWatcher;
    QLabel *m_promptLabel;
    QLineEdit *m_inputLineEdit;
    QFileSystemModel *m_fileSystemModel;
    DirectorySortProxyModel *m_proxyModel;
    QString m_currentFilePath;
    QString m_lastOfficialFilePath;
    QStringList m_siblingFiles;
    int m_currentFileIndex;
    TextAlignMode m_textAlignMode;
    qreal m_zoomFactor;
    InputMode m_inputMode;
    QString m_currentSearchTerm;
    QString m_currentFileSearchTerm;
    QStack<QString> m_history;
    QStack<QString> m_future;
    QStack<QString> m_fileHistory;
    QStack<QString> m_fileFuture;
};
#endif // MAINWINDOW_H