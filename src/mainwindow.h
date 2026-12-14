#pragma once
#include <QMainWindow>

class Canvas;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void newDrawing();
    void openDxf();
    void saveDxf();

private:
    Canvas *m_canvas;
};
