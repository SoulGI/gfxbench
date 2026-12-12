/*
 * Copyright (c) 2005-2025, Kishonti Ltd
 * SPDX-License-Identifier: BSD-3-Clause
 * This file is part of GFXBench. See the top-level LICENSE file for details.
 */
#include "InfoWidget.h"

#include "Dictionary.h"

#include <QMouseEvent>
#include <QEvent>
#include <QLayout>


InfoWidget::InfoWidget(const QString &title, const QIcon& icon, const QString &majorText, const QString &minorText, QWidget *parent)
	: QWidget(parent), m_title(title), m_majorText(majorText), m_minorText(minorText)
{
	ui.setupUi(this);

    if (devicePixelRatio() > 1.0)
    {
        QString arrow = "QLabel { border-image: url(:/retina_arrow.png) 0 0 0 0 stretch stretch; }";
        ui.openArrowLabel->setStyleSheet(arrow);
    }
    ui.titleIcon->setPixmap(icon.pixmap(ui.titleIcon->size()));
    for (QLabel *label : {ui.titleLabel, ui.majorLabel, ui.minorLabel}) {
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
    }
    ui.openArrowLabel->hide();
    m_pressed = nullptr;
    localize();
}

void InfoWidget::localize()
{
    QString title = QtUI::dict(m_title);
    if (m_title == "os") {
        title = QtUI::dict("DesktopOS");
    } else if (m_title.endsWith(" device")) {
        title = QtUI::dict("DesktopDevice").arg(m_title.left(m_title.size() - 7));
    }
    ui.titleLabel->setText(title);
    setMajorText(m_majorText);
    setMinorText(m_minorText);
}

void InfoWidget::setMajorText(const QString &major)
{
    m_majorText = major;
    ui.majorLabel->setText(major == "Unknown" ? QtUI::dict("DesktopUnknown") : major);
    ui.majorLabel->setVisible(!major.isEmpty());
}

QString InfoWidget::majorText()
{
    return m_majorText;
}

void InfoWidget::setMinorText(const QString &minor)
{
    m_minorText = minor;
    ui.minorLabel->setText(minor == "Unknown" ? QtUI::dict("DesktopUnknown") : minor);
    ui.minorLabel->setVisible(!minor.isEmpty());
}

QString InfoWidget::minorText()
{
    return m_minorText;
}

void InfoWidget::showOpenArrow(bool show)
{
    ui.openArrowLabel->setVisible(show);
}

bool InfoWidget::isOpenArrowShown() const
{
    return ui.openArrowLabel->isVisible();
}

void InfoWidget::setPrefix(const std::string &prefix)
{
    m_prefix = prefix;
}

std::string InfoWidget::prefix() const
{
    return m_prefix;
}

void InfoWidget::click()
{
    if(isOpenArrowShown())
    {
        emit clicked();
    }
}

bool InfoWidget::event(QEvent *event)
{
    const bool handled = QWidget::event(event);
    // A scroll area's vertical layout can otherwise compress wrapped labels
    // back to the single-row minimum when a detail panel opens.
    if ((event->type() == QEvent::Resize || event->type() == QEvent::LayoutRequest) && layout()) {
        const int required = qMax(61, layout()->totalHeightForWidth(width()));
        if (minimumHeight() != required) setMinimumHeight(required);
    }
    return handled;
}

void InfoWidget::mousePressEvent(QMouseEvent *event)
{
	if(event->button() == Qt::LeftButton)
    {
        int line = ui.verticalLine->width();
        QRect infoRect = QRect(QPoint(ui.iconPanel->width() + line, 0), ui.infoPanel->size());

        if(infoRect.contains(event->pos()))
        {
            m_pressed = ui.infoPanel;
        }
    }
}

void InfoWidget::mouseReleaseEvent(QMouseEvent *event)
{
	if(event->button() == Qt::LeftButton)
    {
        int line = ui.verticalLine->width();
        QRect infoRect = QRect(QPoint(ui.iconPanel->width() + line, 0), ui.infoPanel->size());

        if(infoRect.contains(event->pos()) && m_pressed == ui.infoPanel)
        {
            this->click();
        }
        m_pressed = 0;
    }
}
