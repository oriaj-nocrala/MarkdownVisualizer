#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QStyleHints>
#include <QTextStream>
#include <QFileInfo>
#include <QDir>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName("Markdown Visualizer");
    QApplication::setApplicationVersion("0.1");

    if (a.styleHints()->colorScheme() == Qt::ColorScheme::Dark) {
        a.setStyleSheet("QWidget { background-color: #2b2b2b; color: #f0f0f0; } QMenuBar::item:selected { background-color: #4f4f4f; } QMenu::item:selected { background-color: #4f4f4f; }");
    }

    QCommandLineParser parser;
    parser.setApplicationDescription("Un visualizador de archivos Markdown simple.");
    
    QCommandLineOption helpOption(QStringList() << "h" << "help", "Muestra la ayuda en la aplicación.");
    parser.addOption(helpOption);
    QCommandLineOption versionOption(QStringList() << "v" << "version", "Muestra la versión de la aplicación.");
    parser.addOption(versionOption);

    parser.addPositionalArgument("ruta", "El archivo Markdown o directorio a abrir.");

    parser.parse(a.arguments());

    if (parser.isSet(versionOption)) {
        QTextStream(stdout) << QApplication::applicationName() << " " << QApplication::applicationVersion() << Qt::endl;
        return 0;
    }

    MainWindow w;

    if (parser.isSet(helpOption)) {
        w.showHelp();
        w.show();
        return a.exec();
    }

    const QStringList args = parser.positionalArguments();
    if (args.isEmpty()) {
        w.showHelp();
        w.show();
        return a.exec();
    }

    const QString pathArg = args.at(0);
    QFileInfo fileInfo(pathArg);

    if (!fileInfo.exists()) {
        QTextStream(stderr) << "Error: El archivo o directorio '" << pathArg << "' no existe." << Qt::endl;
        return 1;
    }

    QString filePathToOpen;
    if (fileInfo.isDir()) {
        QDir dir(pathArg);
        QStringList mdFiles = dir.entryList(QStringList() << "*.md", QDir::Files, QDir::Name);
        if (mdFiles.isEmpty()) {
            QTextStream(stderr) << "Error: No se encontraron archivos .md en el directorio '" << pathArg << "'." << Qt::endl;
            return 1;
        }
        filePathToOpen = dir.absoluteFilePath(mdFiles.first());
    } else {
        filePathToOpen = fileInfo.absoluteFilePath();
    }

    w.loadFile(filePathToOpen);
    w.show();
    return a.exec();
}