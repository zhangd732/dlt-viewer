#include "slpmwidget.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QHeaderView>
#include <QSplitter>
#include <QFont>
#include <QColor>
#include <QDockWidget>

// ── Construction ──────────────────────────────────────────────────────────────

SlpmWidget::SlpmWidget(QWidget *parent) : QWidget(parent)
{
    setWindowTitle("SLPM Decoder");
    setupUi();
}

void SlpmWidget::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(4, 4, 4, 4);
    mainLayout->setSpacing(4);

    // ── Toolbar ──
    auto *toolBar = new QHBoxLayout();

    toolBar->addWidget(new QLabel("协议:"));
    m_protoCombo = new QComboBox();
    m_protoCombo->addItem("Auto");
    m_protoCombo->setMinimumWidth(130);
    toolBar->addWidget(m_protoCombo);
    toolBar->addSpacing(8);

    toolBar->addWidget(new QLabel("ECU:"));
    m_ecuCombo = new QComboBox();
    m_ecuCombo->addItem("All");
    m_ecuCombo->setMinimumWidth(90);
    toolBar->addWidget(m_ecuCombo);
    toolBar->addSpacing(12);

    m_countLabel = new QLabel("共 0 帧");
    toolBar->addWidget(m_countLabel);
    toolBar->addStretch();

    auto *clearBtn = new QPushButton("清空");
    clearBtn->setFixedWidth(54);
    toolBar->addWidget(clearBtn);

    m_maxBtn = new QPushButton("最大化");
    m_maxBtn->setFixedWidth(62);
    m_maxBtn->setToolTip("在独立窗口中最大化显示");
    toolBar->addWidget(m_maxBtn);

    mainLayout->addLayout(toolBar);

    // ── Splitter: table on top, detail below ──
    auto *splitter = new QSplitter(Qt::Vertical);

    m_table = new QTableWidget();
    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels({"时间戳", "ECU", "协议", "原始 Payload", "解码摘要"});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Interactive);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Interactive);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setColumnWidth(0, 130);
    m_table->setColumnWidth(1, 60);
    m_table->setColumnWidth(2, 100);
    m_table->setColumnWidth(3, 235);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(false);
    m_table->verticalHeader()->setDefaultSectionSize(22);
    m_table->verticalHeader()->setVisible(false);
    m_table->setFont(QFont("Courier New", 9));
    splitter->addWidget(m_table);

    m_detail = new QTextEdit();
    m_detail->setReadOnly(true);
    m_detail->setMinimumHeight(180);
    m_detail->setPlaceholderText("点击上方列表中的行查看详情...");
    splitter->addWidget(m_detail);

    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    mainLayout->addWidget(splitter);

    connect(m_table,      &QTableWidget::cellClicked,
            this, &SlpmWidget::onCellClicked);
    connect(m_protoCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SlpmWidget::onProtocolFilterChanged);
    connect(m_ecuCombo,   QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SlpmWidget::onEcuFilterChanged);
    connect(clearBtn,     &QPushButton::clicked, this, &SlpmWidget::onClearClicked);
    connect(m_maxBtn,     &QPushButton::clicked, this, &SlpmWidget::onMaximizeClicked);
}

// ── Public API ────────────────────────────────────────────────────────────────

void SlpmWidget::updateProtocolList(const QList<ProtocolDef> &protocols)
{
    m_protoCombo->blockSignals(true);
    QString current = m_protoCombo->currentText();
    m_protoCombo->clear();
    m_protoCombo->addItem("Auto");
    for (const auto &p : protocols)
        m_protoCombo->addItem(QString("%1  [%2:%3]").arg(p.name, p.appId, p.contextId), p.name);
    int idx = m_protoCombo->findText(current);
    m_protoCombo->setCurrentIndex(qMax(0, idx));
    m_protoCombo->blockSignals(false);
}

void SlpmWidget::addFrames(const QList<DecodedFrame> &frames)
{
    QStringList existingEcus;
    for (int i = 1; i < m_ecuCombo->count(); i++)
        existingEcus.append(m_ecuCombo->itemText(i));

    for (const DecodedFrame &f : frames) {
        m_allFrames.append(f);
        if (!f.ecuId.isEmpty() && !existingEcus.contains(f.ecuId)) {
            existingEcus.append(f.ecuId);
            m_ecuCombo->addItem(f.ecuId);
        }
    }
    rebuildTable();
}

void SlpmWidget::clearAll()
{
    m_allFrames.clear();
    m_filtered.clear();
    m_table->setRowCount(0);
    m_detail->clear();

    m_ecuCombo->blockSignals(true);
    m_ecuCombo->clear();
    m_ecuCombo->addItem("All");
    m_ecuCombo->blockSignals(false);
    m_ecuFilter.clear();

    updateCountLabel();
}

// ── Filtering & table rebuild ─────────────────────────────────────────────────

void SlpmWidget::rebuildTable()
{
    m_filtered.clear();
    for (int i = 0; i < m_allFrames.size(); i++) {
        const DecodedFrame &f = m_allFrames[i];
        if (!m_ecuFilter.isEmpty() && f.ecuId != m_ecuFilter) continue;
        if (!m_protoFilter.isEmpty() && f.protocolName != m_protoFilter) continue;
        m_filtered.append(i);
    }

    m_table->setUpdatesEnabled(false);
    m_table->blockSignals(true);
    m_table->setRowCount(m_filtered.size());

    for (int row = 0; row < m_filtered.size(); row++) {
        const DecodedFrame &f  = m_allFrames[m_filtered[row]];
        QColor bg              = rowBgColor(f);
        QColor fg              = f.validLength ? Qt::black : QColor(0x77, 0x77, 0x77);

        QString hexStr  = rawHex(f.rawPayload);
        QString protoStr = f.matched ? f.protocolName : QString("? %1:%2").arg(f.appId, f.contextId);
        QString summary  = f.validLength ? f.summary
                                         : QString("[异常帧 len=%1]").arg(f.rawPayload.size());

        auto makeItem = [&](const QString &text) {
            auto *item = new QTableWidgetItem(text);
            item->setBackground(bg);
            item->setForeground(fg);
            return item;
        };

        m_table->setItem(row, 0, makeItem(f.timestamp));
        m_table->setItem(row, 1, makeItem(f.ecuId));
        m_table->setItem(row, 2, makeItem(protoStr));
        m_table->setItem(row, 3, makeItem(hexStr));
        m_table->setItem(row, 4, makeItem(summary));
    }

    m_table->blockSignals(false);
    m_table->setUpdatesEnabled(true);
    updateCountLabel();
}

// ── Detail panel ─────────────────────────────────────────────────────────────

void SlpmWidget::showDetail(int filteredRow)
{
    if (filteredRow < 0 || filteredRow >= m_filtered.size()) return;
    const DecodedFrame &f = m_allFrames[m_filtered[filteredRow]];
    m_detail->setHtml(buildDetailHtml(f));
}

QString SlpmWidget::buildDetailHtml(const DecodedFrame &f) const
{
    // ── Anomalous / unmatched frames ──
    if (!f.validLength) {
        return QString(
            "<p style='color:gray'><b>异常帧</b> — Payload 长度 %1 字节，期望 %2 字节</p>"
            "<p>协议: %3 | ECU: %4</p>"
            "<p>原始数据: <tt>%5</tt></p>")
            .arg(f.rawPayload.size()).arg(f.rawPayload.size())
            .arg(f.matched ? f.protocolName : "未匹配")
            .arg(f.ecuId)
            .arg(rawHex(f.rawPayload, 64).toHtmlEscaped());
    }
    if (!f.matched) {
        return QString(
            "<p><b>[未匹配帧]</b> AppId=%1 CtxId=%2 ECU=%3</p>"
            "<p><tt>%4</tt></p>")
            .arg(f.appId.toHtmlEscaped(), f.contextId.toHtmlEscaped(),
                 f.ecuId.toHtmlEscaped(),
                 rawHex(f.rawPayload, 64).toHtmlEscaped());
    }

    QString html;
    html += "<table cellpadding='2' cellspacing='0'>";

    // ── Header line (from summaryTemplate) ──
    if (!f.detailHeader.isEmpty()) {
        html += QString("<tr><td colspan='2' style='background:#f8f9fa; padding:4px'>"
                        "<b>%1</b></td></tr>").arg(f.detailHeader.toHtmlEscaped());
        html += "<tr><td colspan='2'><hr/></td></tr>";
    }

    // ── Fields ──
    for (const DecodedField &df : f.fields) {
        if (df.hidden) continue;

        if (df.type == "enum_array") {
            html += QString("<tr><td colspan='2'><b>%1</b></td></tr>")
                        .arg(df.label.toHtmlEscaped());
            if (df.display == "grid") {
                html += "<tr><td colspan='2'>";
                html += "<table border='1' cellpadding='4' cellspacing='0'>";
                int cols = 4;
                int rows = (df.arrayItems.size() + cols - 1) / cols;
                for (int r = 0; r < rows; r++) {
                    html += "<tr>";
                    for (int c = 0; c < cols; c++) {
                        int idx = r * cols + c;
                        if (idx >= df.arrayItems.size()) {
                            html += "<td></td>";
                            continue;
                        }
                        const auto &item = df.arrayItems[idx];
                        // Color cells by state (Wake=green, Pre/WaitSleep=yellow, Sleep=gray-blue)
                        QString cellDisp = item.second;
                        QString bg = "#e2eafc", fg = "#6c757d";
                        if      (cellDisp.startsWith("Com_WakeMode"))       { bg = "#d4edda"; fg = "#155724"; }
                        else if (cellDisp.startsWith("Com_PreSleepMode"))   { bg = "#fff3cd"; fg = "#856404"; }
                        else if (cellDisp.startsWith("Com_WaitSleepMode"))  { bg = "#fff3cd"; fg = "#856404"; }
                        html += QString("<td bgcolor='%1'><font color='%2'>"
                                        "<b>%3</b><br>%4</font></td>")
                                    .arg(bg, fg,
                                         item.first.toHtmlEscaped(),
                                         cellDisp.toHtmlEscaped());
                    }
                    html += "</tr>";
                }
                html += "</table></td></tr>";
            } else {
                for (const auto &item : df.arrayItems) {
                    html += QString("<tr><td>&nbsp;&nbsp;%1:</td><td>%2</td></tr>")
                                .arg(item.first.toHtmlEscaped(), item.second.toHtmlEscaped());
                }
            }
            html += "<tr><td colspan='2'><hr/></td></tr>";
            continue;
        }

        // ── Scalar field with compareWith ──
        if (!df.changeDirection.isEmpty()) {
            QString arrowColor, arrowIcon;
            if      (df.changeDirection == "wakeup")   { arrowColor = "#28a745"; arrowIcon = "&#x26A1;"; }
            else if (df.changeDirection == "sleep")     { arrowColor = "#0d6efd"; arrowIcon = "&#x1F319;"; }
            else                                        { arrowColor = "#888888"; arrowIcon = "&#x27A1;"; }

            QString changeHtml = df.changeLabel.isEmpty()
                ? QString("<font color='%1'>%2 无变化</font>").arg(arrowColor, arrowIcon)
                : QString("<font color='%1'><b>%2 %3</b></font>")
                      .arg(arrowColor, arrowIcon, df.changeLabel.toHtmlEscaped());

            html += QString("<tr><td>&nbsp;&nbsp;%1 (当前):</td><td><b>%2</b></td></tr>")
                        .arg(df.label.toHtmlEscaped(), df.displayValue.toHtmlEscaped());
            html += QString("<tr><td>&nbsp;&nbsp;变化:</td><td>%1</td></tr>").arg(changeHtml);
            html += "<tr><td colspan='2'><hr/></td></tr>";
            continue;
        }

        // ── Highlight coloring ──
        QString valueHtml;
        if (df.highlight == "error") {
            valueHtml = QString("<font color='#dc3545'><b>&#x26A0; %1</b></font>")
                            .arg(df.displayValue.toHtmlEscaped());
        } else if (df.highlight == "warning") {
            valueHtml = QString("<font color='#e6a817'><b>%1</b></font>")
                            .arg(df.displayValue.toHtmlEscaped());
        } else {
            valueHtml = df.displayValue.toHtmlEscaped();
            if (df.color.isValid()) {
                valueHtml = QString("<font color='%1'>%2</font>")
                                .arg(df.color.name(), df.displayValue.toHtmlEscaped());
            }
        }
        html += QString("<tr><td>&nbsp;&nbsp;%1:</td><td>%2</td></tr>")
                    .arg(df.label.toHtmlEscaped(), valueHtml);
    }

    // ── Raw payload footer ──
    html += QString("<tr><td colspan='2'><hr/></td></tr>");
    html += QString("<tr><td colspan='2'><small><b>原始 Payload:</b> "
                    "<tt>%1</tt></small></td></tr>")
                .arg(rawHex(f.rawPayload, 64).toHtmlEscaped());
    html += "</table>";
    return html;
}

// ── Helpers ───────────────────────────────────────────────────────────────────

QColor SlpmWidget::rowBgColor(const DecodedFrame &f) const
{
    if (!f.validLength || !f.matched)
        return QColor(0xe9, 0xec, 0xef); // gray for anomalous/unmatched

    // Use the background color of the first field that has a non-default color match
    for (const auto &df : f.fields) {
        if (df.color.isValid()) return df.color;
    }
    return Qt::white;
}

QString SlpmWidget::rawHex(const QByteArray &data, int maxBytes) const
{
    return QString(data.left(maxBytes).toHex(' ')).toUpper();
}

void SlpmWidget::updateCountLabel()
{
    int total    = m_allFrames.size();
    int filtered = m_filtered.size();
    if (filtered == total)
        m_countLabel->setText(QString("共 %1 帧").arg(total));
    else
        m_countLabel->setText(QString("%1 / %2 帧").arg(filtered).arg(total));
}

// ── Slots ─────────────────────────────────────────────────────────────────────

void SlpmWidget::onCellClicked(int row, int /*col*/) { showDetail(row); }

void SlpmWidget::onProtocolFilterChanged(int idx)
{
    // idx 0 = "Auto" (empty filter); idx > 0 → use the stored data (protocol name)
    m_protoFilter = (idx <= 0) ? QString() : m_protoCombo->itemData(idx).toString();
    rebuildTable();
}

void SlpmWidget::onEcuFilterChanged(int idx)
{
    m_ecuFilter = (idx <= 0) ? QString() : m_ecuCombo->itemText(idx);
    rebuildTable();
}

void SlpmWidget::onClearClicked() { clearAll(); }

void SlpmWidget::onMaximizeClicked()
{
    QDockWidget *dock = nullptr;
    QWidget *p = parentWidget();
    while (p) {
        dock = qobject_cast<QDockWidget *>(p);
        if (dock) break;
        p = p->parentWidget();
    }

    if (dock) {
        if (!dock->isFloating()) {
            dock->setFloating(true);
            dock->showMaximized();
            m_maxBtn->setText("还原");
        } else if (dock->isMaximized()) {
            dock->showNormal();
            m_maxBtn->setText("最大化");
        } else {
            dock->showMaximized();
            m_maxBtn->setText("还原");
        }
    } else {
        if (isMaximized()) { showNormal(); m_maxBtn->setText("最大化"); }
        else               { showMaximized(); m_maxBtn->setText("还原"); }
    }
}
