/*
 * Copyright (c) 2005-2025, Kishonti Ltd
 * SPDX-License-Identifier: BSD-3-Clause
 * This file is part of GFXBench. See the top-level LICENSE file for details.
 */
#include "DeviceWidget.h"
#include <QMouseEvent>
#include <QResizeEvent>
#include <QFontMetrics>
#include "Dictionary.h"

using namespace QtUI;

DeviceWidget::DeviceWidget(QWidget *parent) : QWidget(parent)
{
	ui.setupUi(this);
    
    m_devicePixelRatio = 1.0;
#if (QT_VERSION >= QT_VERSION_CHECK(5, 0, 0))
    m_devicePixelRatio = devicePixelRatio();
#endif
    
    if(m_devicePixelRatio > 1.0)
    {
        QString chip =
        "QLabel#imageLabel { \
            border-image: url(:/retina_cpu.png) 0 0 0 0 stretch stretch; \
        }";
        ui.imageLabel->setStyleSheet(chip);
    }
    ui.commentLabel->hide();
    ui.deviceNameLabel->installEventFilter(this);
    ui.deviceNameLabel->setTextFormat(Qt::PlainText);
    ui.deviceNameLabel->setWordWrap(false);
    ui.deviceNameLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    ui.radioButton->setCursor(Qt::PointingHandCursor);
    setCursor(Qt::PointingHandCursor);

	connect(ui.radioButton, SIGNAL(toggled(bool)), this, SLOT(onRadioButtonToggled(bool)));
}

QModelIndex DeviceWidget::modelIndex() const
{
    return m_modelIndex;
}

void DeviceWidget::setModelIndex(const QModelIndex& modelIndex)
{
    m_modelIndex = modelIndex;
}

bool DeviceWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == ui.deviceNameLabel && (event->type() == QEvent::Resize || event->type() == QEvent::FontChange))
        updateDeviceName();
    return QWidget::eventFilter(watched, event);
}

void DeviceWidget::mousePressEvent(QMouseEvent *event)
{
    m_pressed = event->button() == Qt::LeftButton;
    if (!m_pressed)
        QWidget::mousePressEvent(event);
}

void DeviceWidget::mouseReleaseEvent(QMouseEvent *event)
{
    const bool activate = m_pressed && event->button() == Qt::LeftButton && rect().contains(event->pos());
    m_pressed = false;
    if (activate)
        ui.radioButton->click();
    else
        QWidget::mouseReleaseEvent(event);
}

void DeviceWidget::onRadioButtonToggled(bool checked)
{
    if (!checked) {
        ui.radioButton->blockSignals(true);
        ui.radioButton->setChecked(true);
        ui.radioButton->blockSignals(false);
        return;
    }
    setChecked(checked);
    emit toggled(checked);
}

void DeviceWidget::setDisabled(bool set)
{
    this->setEnabled(!set);
}

QString DeviceWidget::deviceText()
{
	return m_modelIndex.data(Qt::DisplayRole).toString();
}

void DeviceWidget::setEnabled(bool set)
{
    QWidget::setEnabled(set);
    if(set)
    {
        ui.radioButton->show();
        ui.commentLabel->hide();
    }
    else
    {
        ui.radioButton->hide();
        ui.commentLabel->show();
    }
}

void DeviceWidget::setChecked(bool set)
{
    ui.radioButton->blockSignals(true);
    ui.radioButton->setChecked(set);
    ui.radioButton->blockSignals(false);
    const QString color = property(set ? "selectColor" : "unselectColor").toString();
    ui.contentWidget->setStyleSheet(QString("QWidget#contentWidget { background-color: %1; }").arg(color));
}

bool DeviceWidget::isChecked()
{
	return ui.radioButton->isChecked();
}

void DeviceWidget::setDeviceType(const std::string &type)
{
    QString chip =
    "QLabel#imageLabel { \
    border-image: url(:/%1) 0 0 0 0 stretch stretch; \
    }";
    QString pic;

    if(m_devicePixelRatio > 1.0)
    {
        pic = "retina_";
    }
    
    QString qtype = QString::fromStdString(type);
    if(qtype == "ACC")
    {
        pic.append("config_acc");
    }
    else if(qtype == "CPU")
    {
        pic.append("config_cpu");
    }
    else if(qtype == "dGPU")
    {
        pic.append("config_dgpu");
    }
    else if(qtype == "iGPU")
    {
        pic.append("config_igpu");
    }
    else if(qtype == "mGPU")
    {
        pic.append("config_mgpu");
    }
    else if(qtype == "CPU-iGPU")
    {
        pic.append("config_soc");
    }
    const bool hasIcon = !pic.isEmpty() && pic != "retina_";
    ui.imageLabel->setVisible(hasIcon);
    if (!hasIcon)
        return;
    pic.append(".png");
    QString css = chip.arg(pic);
    ui.imageLabel->setStyleSheet(css);
}

void DeviceWidget::setDeviceName(const std::string &name)
{
    m_deviceText = QString::fromStdString(name);
    ui.deviceNameLabel->setToolTip(m_deviceText);
    ui.radioButton->setAccessibleName(m_deviceText);
    updateDeviceName();
}

void DeviceWidget::updateDeviceName()
{
    QLabel *label = ui.deviceNameLabel;
    label->setText(label->fontMetrics().elidedText(m_deviceText, Qt::ElideMiddle, label->contentsRect().width()));
}

void DeviceWidget::setComment(const std::string &comment)
{
    ui.commentLabel->setText(dict(comment.c_str()));
}
