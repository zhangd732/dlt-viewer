#pragma once
#include "slpmdecoder.h"
#include <QWidget>
#include <QList>

class QTableWidget;
class QTextEdit;
class QComboBox;
class QLabel;
class QPushButton;

class SlpmWidget : public QWidget {
    Q_OBJECT
public:
    explicit SlpmWidget(QWidget *parent = nullptr);

    void addFrames(const QList<SlpmFrame> &frames);
    void clearAll();

private slots:
    void onCellClicked(int row, int col);
    void onEcuFilterChanged(int idx);
    void onClearClicked();
    void onExportCsvClicked();
    void onMaximizeClicked();

private:
    void setupUi();
    void rebuildTable();
    void showDetail(int filteredRow);
    void updateCountLabel();
    QColor rowColor(const SlpmFrame &f) const;

    QTableWidget     *m_table      = nullptr;
    QTextEdit        *m_detail     = nullptr;
    QComboBox        *m_ecuCombo   = nullptr;
    QLabel           *m_countLabel = nullptr;
    QPushButton      *m_maxBtn     = nullptr;

    QList<SlpmFrame>  m_allFrames;
    QList<int>        m_filtered;   // indices into m_allFrames matching ECU filter
    QString           m_ecuFilter;  // empty = All
};
