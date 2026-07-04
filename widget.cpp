#include "widget.h"
#include "ui_widget.h"
#include <QFileDialog>
#include <QProcess>
#include <QRegularExpression>
#include <QFileInfo>
#include <QCoreApplication>

QString inputIso, outputIso;

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);
    setWindowTitle("IsoLite");
	this->setMaximumSize(466,232);
	this->setMinimumSize(466,232);
}

Widget::~Widget() {
    delete ui;
}

// Botão ISO entrada
void Widget::on_btnInput_clicked() {
    inputIso = QFileDialog::getOpenFileName(this, "Escolha ISO", "", "*.iso");
    ui->btnInput->setIcon(QIcon(":/icons/cd_yellow.svg"));
    ui->btnInput->setIconSize(QSize(64,64));
}

// Botão ISO saída
void Widget::on_btnOutput_clicked() {
    if (!inputIso.isEmpty())
        outputIso = QFileDialog::getSaveFileName(this, "Salvar ISO", "", "*.iso");
    ui->btnOutput->setIcon(QIcon(":/icons/cd_green.svg"));
    ui->btnOutput->setIconSize(QSize(64,64));
}

// Botão Run
void Widget::on_btnRun_clicked() {
    if (!inputIso.isEmpty() && !outputIso.isEmpty()) {
        QString ddPath = QCoreApplication::applicationDirPath() + "/dd";

        QStringList args;
        args << QString("if=%1").arg(inputIso)
             << QString("of=%2").arg(outputIso)
             << "skip=387"
             << "bs=1M"
	     << "oflag=sync"
             << "status=progress"; // mostra progresso no stdout

        QProcess *process = new QProcess(this);

        // Captura progresso (stderr)
        connect(process, &QProcess::readyReadStandardError, this, [=]() {
            QByteArray output = process->readAllStandardError();
            QString text(output);

            QRegularExpression re("(\\d+) bytes");
            QRegularExpressionMatch match = re.match(text);
            if (match.hasMatch()) {
                qint64 bytesCopied = match.captured(1).toLongLong();
                QFileInfo fi(inputIso);
                qint64 totalSize = fi.size();
                int percent = int((bytesCopied * 100) / totalSize);
                ui->progressBar->setValue(percent);
            }
        });

        // Força 100% ao terminar
        connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                this, [=](int exitCode, QProcess::ExitStatus status) {
                    Q_UNUSED(exitCode);
                    Q_UNUSED(status);
                    ui->progressBar->setValue(100);
                });

        process->start(ddPath, args);

    }
}
