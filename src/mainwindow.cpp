#include "mainwindow.h"
#include "canvas.h"
#include "dxf.h"
#include <QToolBar>
#include <QMenuBar>
#include <QStatusBar>
#include <QActionGroup>
#include <QFileDialog>
#include <QMessageBox>
#include <QFileInfo>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle(tr("Basit CAD"));
    resize(1100, 750);

    m_canvas = new Canvas(this);
    setCentralWidget(m_canvas);
    connect(m_canvas, &Canvas::statusMessage, statusBar(), [this](const QString &m) {
        statusBar()->showMessage(m);
    });

    // --- Dosya menüsü ---
    QMenu *fileMenu = menuBar()->addMenu(tr("&Dosya"));
    QAction *aNew  = fileMenu->addAction(tr("&Yeni"), QKeySequence::New, this, &MainWindow::newDrawing);
    QAction *aOpen = fileMenu->addAction(tr("DXF &Aç (İçe aktar)..."), QKeySequence::Open, this, &MainWindow::openDxf);
    QAction *aSave = fileMenu->addAction(tr("DXF &Kaydet (Dışa aktar)..."), QKeySequence::Save, this, &MainWindow::saveDxf);
    fileMenu->addSeparator();
    fileMenu->addAction(tr("Çı&kış"), QKeySequence::Quit, this, &QWidget::close);

    // --- Düzen menüsü: Geri al / İleri al ---
    QMenu *editMenu = menuBar()->addMenu(tr("D&üzen"));
    QAction *aUndo = m_canvas->undoStack()->createUndoAction(this, tr("Geri al"));
    aUndo->setShortcut(QKeySequence::Undo);
    QAction *aRedo = m_canvas->undoStack()->createRedoAction(this, tr("İleri al"));
    aRedo->setShortcuts({QKeySequence::Redo, QKeySequence(Qt::CTRL | Qt::Key_Y)});
    editMenu->addAction(aUndo);
    editMenu->addAction(aRedo);
    editMenu->addSeparator();
    QAction *aClear = editMenu->addAction(tr("Tümünü sil"), this, [this] {
        m_canvas->setShapesUndoable({}, tr("Tümünü sil"));
    });

    // --- Görünüm ---
    QMenu *viewMenu = menuBar()->addMenu(tr("&Görünüm"));
    QAction *aFit = viewMenu->addAction(tr("Tümünü göster"), QKeySequence(Qt::Key_F), m_canvas, &Canvas::zoomToFit);
    QAction *aSnap = viewMenu->addAction(tr("Izgaraya yapış"));
    aSnap->setCheckable(true);
    aSnap->setChecked(true);
    aSnap->setShortcut(Qt::Key_F9);
    connect(aSnap, &QAction::toggled, m_canvas, &Canvas::setSnap);

    // --- Çizim araçları ---
    QMenu *drawMenu = menuBar()->addMenu(tr("Ç&iz"));
    auto *group = new QActionGroup(this);
    auto makeTool = [&](const QString &name, const QKeySequence &key, Canvas::Tool t) {
        QAction *a = drawMenu->addAction(name);
        a->setCheckable(true);
        a->setShortcut(key);
        group->addAction(a);
        connect(a, &QAction::triggered, m_canvas, [this, t] { m_canvas->setTool(t); });
        return a;
    };
    QAction *tLine   = makeTool(tr("Çizgi (L)"), Qt::Key_L, Canvas::ToolLine);
    QAction *tRect   = makeTool(tr("Kare (R)"),  Qt::Key_R, Canvas::ToolRect);
    QAction *tCircle = makeTool(tr("Daire (C)"), Qt::Key_C, Canvas::ToolCircle);
    QAction *tArc    = makeTool(tr("Yay (A)"),   Qt::Key_A, Canvas::ToolArc);
    tLine->setChecked(true);

    // --- Araç çubuğu ---
    QToolBar *tb = addToolBar(tr("Araçlar"));
    tb->setToolButtonStyle(Qt::ToolButtonTextOnly);
    tb->addAction(aNew); tb->addAction(aOpen); tb->addAction(aSave);
    tb->addSeparator();
    tb->addAction(aUndo); tb->addAction(aRedo);
    tb->addSeparator();
    tb->addAction(tLine); tb->addAction(tRect); tb->addAction(tCircle); tb->addAction(tArc);
    tb->addSeparator();
    tb->addAction(aFit); tb->addAction(aSnap); tb->addAction(aClear);

    m_canvas->setTool(Canvas::ToolLine);
    m_canvas->setFocus();
}

void MainWindow::newDrawing()
{
    m_canvas->undoStack()->clear();
    m_canvas->rawSetShapes({});
    m_canvas->zoomToFit();
    setWindowTitle(tr("Basit CAD"));
}

void MainWindow::openDxf()
{
    QString fn = QFileDialog::getOpenFileName(this, tr("DXF aç"), {}, tr("DXF dosyaları (*.dxf)"));
    if (fn.isEmpty()) return;
    QVector<Shape> shapes;
    QString err;
    if (!Dxf::load(fn, shapes, &err)) {
        QMessageBox::warning(this, tr("Hata"), tr("Dosya okunamadı:\n%1").arg(err));
        return;
    }
    m_canvas->setShapesUndoable(shapes, tr("DXF aç"));   // açma işlemi de geri alınabilir
    m_canvas->zoomToFit();
    setWindowTitle(tr("Basit CAD - %1").arg(QFileInfo(fn).fileName()));
    statusBar()->showMessage(tr("%1 nesne yüklendi").arg(shapes.size()), 4000);
}

void MainWindow::saveDxf()
{
    QString fn = QFileDialog::getSaveFileName(this, tr("DXF kaydet"), "cizim.dxf", tr("DXF dosyaları (*.dxf)"));
    if (fn.isEmpty()) return;
    if (!fn.endsWith(".dxf", Qt::CaseInsensitive)) fn += ".dxf";
    QString err;
    if (!Dxf::save(fn, m_canvas->shapes(), &err)) {
        QMessageBox::warning(this, tr("Hata"), tr("Kaydedilemedi:\n%1").arg(err));
        return;
    }
    setWindowTitle(tr("Basit CAD - %1").arg(QFileInfo(fn).fileName()));
    statusBar()->showMessage(tr("Kaydedildi: %1").arg(fn), 4000);
}
