/*
 * Copyright (c) 2005-2025, Kishonti Ltd
 * SPDX-License-Identifier: BSD-3-Clause
 * This file is part of GFXBench. See the top-level LICENSE file for details.
 */
#include "InfoPage.h"

#include "InfoWidget.h"
#include "InfoDetailWidget.h"
#include "Dictionary.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>
#include <QScrollBar>
#include <QTimer>
#include <cassert>



using namespace QtUI;

namespace {
// SystemInfoItem exposes the full typed attributes as JSON even for compact rows.
QJsonObject attributes(const QModelIndex &index)
{
    return QJsonDocument::fromJson(index.data(Kishonti::AttributesRole).toByteArray()).object();
}

bool isCamera(const QString &title)
{
    return title == "frontCamera" || title == "backCamera";
}

QString cameraTitle(const QString &type)
{
    if (type == "CAMERA_TYPE_FRONT") return "frontcamera";
    if (type == "CAMERA_TYPE_BACK") return "backcamera";
    return "DesktopCamera"; // DirectShow does not report orientation.
}

QString resolution(const QJsonObject &data, const QString &prefix)
{
    const int width = data.value(prefix + "WidthPixels").toInt();
    const int height = data.value(prefix + "HeightPixels").toInt();
    const double mp = data.value(prefix + "ResolutionMP").toDouble();
    QString text;
    if (width > 0 && height > 0)
        text = QStringLiteral("%1 \u00d7 %2").arg(width).arg(height);
    if (mp > 0) {
        const QString size = QString::number(mp, 'g', 4) + " MP";
        text = text.isEmpty() ? size : text + " (" + size + ")";
    }
    return text;
}

QString featureName(const QString &key)
{
    if (key == "wifi") return "Wi-Fi";
    if (key == "bluetooth") return dict("FeatureBluetooth");
    if (key == "accelerometer") return dict("FeatureAccelerometer");
    if (key == "camera (face)") return dict("frontcamera");
    return dict(key);
}

void localizeSummary(InfoWidget *row)
{
    row->localize();
    const QModelIndex index = row->modelIndex();
    const QString title = index.data().toString();
    if (title == "os") {
        const QString build = index.data(Kishonti::MinorRole).toString();
        if (build.startsWith("OS Build "))
            row->setMinorText(dict("DesktopBuild").arg(build.mid(9)));
    } else if (title == "cpu") {
        const QJsonObject data = attributes(index);
        const int cores = data.value("cores").toInt(-1);
        const int threads = data.value("threads").toInt(-1);
        if (cores >= 0 || threads >= 0)
            row->setMinorText(dict("DesktopCores").arg(cores < 0 ? dict("DesktopUnknown") : QString::number(cores),
                                                       threads < 0 ? dict("DesktopUnknown") : QString::number(threads)));
    } else if (title == "battery") {
        const QJsonObject data = attributes(index);
        const double level = data.value("level").toDouble(-1);
        QStringList parts;
        if (level >= 0 && level <= 1) parts << QString::number(level * 100, 'f', 1) + "%";
        const int connected = data.value("isConnected").toInt(-1);
        if (connected == 0 || connected == 1)
            parts << dict(connected ? "DesktopConnected" : "DesktopDisconnected");
        if (!parts.isEmpty()) row->setMinorText(parts.join(QStringLiteral(" \u00b7 ")));
    } else if (isCamera(title)) {
        const QJsonObject data = attributes(index);
        const QString name = data.value("name").toString().trimmed();
        row->setMajorText(name.isEmpty() ? dict("DesktopUnknown") : name);
        const QString video = resolution(data, "video");
        const QString picture = resolution(data, "picture");
        if (!video.isEmpty()) row->setMinorText(dict("Camera_Video") + ": " + video);
        else if (!picture.isEmpty()) row->setMinorText(dict("Camera_Picture") + ": " + picture);
    } else if (title == "features") {
        const QJsonObject data = attributes(index);
        QStringList supported;
        for (auto it = data.begin(); it != data.end(); ++it)
            if (it.value().toInt() == 1) supported << featureName(it.key());
        row->setMajorText(supported.isEmpty() ? dict("NotSupported") : supported.join(", "));
    }
}
} // namespace



InfoPage::InfoPage(QWidget *parent):
    QWidget(parent),
    mInfoShown(nullptr),
    mBenchmarkService(nullptr)
{
	ui.setupUi(this);
    ui.detailPanel->hide();

    const bool success = QObject::connect(
            ui.detailCloseButton, &QPushButton::clicked,
            this, &InfoPage::onDetailCloseButtonClicked);
    assert(success);

    localize();

    Q_UNUSED(success)
}



void InfoPage::setBenchmarkService(BenchmarkService* benchmarkService)
{
    mBenchmarkService = benchmarkService;
}



void InfoPage::setSystemInfoListModel(CursorListModel* systemInfoListModel)
{
    mSystemInfoListModel = systemInfoListModel;

    bool success = QObject::connect(systemInfoListModel, &CursorListModel::modelReset, this, &InfoPage::updateSystemInfo);
    assert(success);

    success = QObject::connect(systemInfoListModel, &CursorListModel::dataChanged, this, &InfoPage::updateSystemInfo);
    assert(success);

    success = QObject::connect(&mAttributeListModel, &CursorListModel::modelReset, this, &InfoPage::updateAttributes);
    assert(success);

    success = QObject::connect(&mAttributeListModel, &CursorListModel::dataChanged, this, &InfoPage::updateAttributes);
    assert(success);

    Q_UNUSED(success)

    updateSystemInfo();
}



void InfoPage::localize()
{
    ui.sectionTitleLabel->setText(dict("TabInfo"));
    ui.detailCloseButton->setText(dict("Close"));
    QString appNamelower = QApplication::applicationName().toLower();
    if(appNamelower.contains("gfxbench"))
    {
        ui.detailTitleLabel->setText(dict("TabGlInfo"));
    }
    else if(appNamelower.contains("compubench"))
    {
        ui.detailTitleLabel->setText(dict("TabClInfo"));
    }

    for(int i(0); i < ui.systemInfoScrollWidget->count(); i++)
    {
        InfoWidget *w = (InfoWidget*) ui.systemInfoScrollWidget->widgetAt(i);
        localizeSummary(w);
    }
    if (mInfoShown) updateAttributes();
}



void InfoPage::onInfoClicked()
{
    auto *row = qobject_cast<InfoWidget *>(sender());
    if (!row) return;
    if (row == mInfoShown) {
        onDetailCloseButtonClicked();
        return;
    }
    showDetails(row);
    ui.systemInfoDetailsScrollWidget->verticalScrollBar()->setValue(0);
}

void InfoPage::showDetails(InfoWidget *row)
{
    const QModelIndex index = row->modelIndex();
    mInfoShown = row; // setCursor emits modelReset synchronously.
    mShownAttributes = index.data(Kishonti::AttributesRole).toByteArray();
    mAttributeListModel.setCursor(mBenchmarkService->getSystemInfoAttributes(
            index.data(Kishonti::RowIdRole).toLongLong()));
    ui.detailPanel->show();
}

void InfoPage::onDetailCloseButtonClicked()
{
    mInfoShown = nullptr;
    mShownAttributes.clear();
    ui.detailPanel->hide();
    mAttributeListModel.setCursor(nullptr);
}

void InfoPage::updateSystemInfo()
{
    // Row IDs are positions, not hardware IDs. Match the device as well, so
    // removing one GPU cannot silently select the next GPU in its place.
    QStringList keys;
    for (int i = 0; i < mSystemInfoListModel->rowCount(); ++i) {
        const QModelIndex index = mSystemInfoListModel->index(i);
        const QString title = index.data().toString();
        QString name = index.data(Kishonti::MajorRole).toString();
        if (isCamera(title)) name = attributes(index).value("name").toString();
        if (title.compare("battery", Qt::CaseInsensitive) == 0) name.clear();
        keys << title + QChar(0x1f) + name;
    }

    auto *list = ui.systemInfoScrollWidget;
    int selected = -1;
    for (int i = 0; mInfoShown && i < list->count(); ++i) {
        if (list->widgetAt(i) == mInfoShown) { selected = i; break; }
    }
    // Qt 5.15.2 QList equality uses stdext iterators removed in newer MSVC.
    bool rebuild = keys.size() != mRowKeys.size();
    for (int i = 0; !rebuild && i < keys.size(); ++i)
        rebuild = keys.at(i) != mRowKeys.at(i);
    int restore = selected;
    const int leftPos = list->verticalScrollBar()->value();
    const int rightPos = ui.systemInfoDetailsScrollWidget->verticalScrollBar()->value();
    if (rebuild) {
        if (selected >= 0) {
            const QString key = mRowKeys.value(selected);
            restore = keys.count(key) == 1 ? keys.indexOf(key) : -1;
        }
        mInfoShown = nullptr;
        list->clear();
        mRowKeys = keys;
    }

    // Battery polling notifies the entire model. Rebind fresh indices even
    // after a model reset, without throwing away widgets or scroll positions.
    InfoWidget *current = nullptr;
    for (int i = 0; i < keys.size(); ++i) {
        const QModelIndex index = mSystemInfoListModel->index(i);
        const QString title = index.data().toString();
        const bool compact = isCamera(title) || title == "features";
        const QJsonObject data = compact ? attributes(index) : QJsonObject();
        InfoWidget *row;
        if (rebuild) {
            row = new InfoWidget(isCamera(title) ? cameraTitle(data.value("type").toString()) : title,
                    qvariant_cast<QIcon>(index.data(Qt::DecorationRole)), QString(), QString(), this);
            connect(row, &InfoWidget::clicked, this, &InfoPage::onInfoClicked);
            list->addWidget(row);
        } else {
            row = static_cast<InfoWidget *>(list->widgetAt(i));
        }
        row->setModelIndex(index);
        row->setMajorText(index.data(Kishonti::MajorRole).toString());
        row->setMinorText(index.data(Kishonti::MinorRole).toString());
        localizeSummary(row);
        const bool available = index.flags().testFlag(Qt::ItemIsEnabled) || !data.isEmpty();
        row->showOpenArrow(available);
        if (i == restore && available) current = row;
    }

    if (rebuild) {
        QTimer::singleShot(0, this, [list, leftPos]() {
            list->verticalScrollBar()->setValue(leftPos);
        });
    }
    if (selected < 0) return;
    if (!current) {
        onDetailCloseButtonClicked();
        return;
    }
    if (rebuild || current->modelIndex().data(Kishonti::AttributesRole).toByteArray() != mShownAttributes) {
        showDetails(current);
        QTimer::singleShot(0, this, [this, current, rightPos]() {
            if (mInfoShown == current)
                ui.systemInfoDetailsScrollWidget->verticalScrollBar()->setValue(rightPos);
        });
    }
}

void InfoPage::updateAttributes()
{
    ui.systemInfoDetailsScrollWidget->clear();
    if (!mInfoShown) return;
    ui.detailTitleLabel->setText(mInfoShown->displayTitle());
    const QModelIndex item = mInfoShown->modelIndex();
    const QString title = item.data().toString();
    const auto add = [this](const QString &key, const QString &value) {
        auto *list = ui.systemInfoDetailsScrollWidget;
        list->addWidget(InfoDetailWidget::createDetail(key, value, list));
    };
    if (isCamera(title)) {
        const QJsonObject data = attributes(item);
        const QString unknown = dict("DesktopUnknown");
        add(dict("DesktopCameraName"), mInfoShown->majorText());
        const QString type = data.value("type").toString();
        add(dict("DesktopCameraType"), type.isEmpty() ? unknown :
            (cameraTitle(type) == "DesktopCamera" ? type : dict(cameraTitle(type))));
        const QString picture = resolution(data, "picture");
        const QString video = resolution(data, "video");
        add(dict("Camera_Picture"), picture.isEmpty() ? unknown : picture);
        add(dict("Camera_Video"), video.isEmpty() ? unknown : video);
        // WindowsDeviceInfoCollector never probes these flags. Its default false
        // is not evidence of missing hardware support. Omit unprobed flags.
        for (const QString &suffix : QStringList{"Autofocus", "Flash", "FaceDetection", "Hdr", "TouchFocus"}) {
            const int flag = data.value("has" + suffix).toInt(-1);
#ifdef Q_OS_WIN
            if (flag != 1) continue;
#endif
            if (flag == 0 || flag == 1)
                add(dict(suffix == "Hdr" ? QString("Camera_HDR") : "Camera_" + suffix),
                    dict(flag ? "Supported" : "NotSupported"));
        }
        return;
    }
    for (int i = 0; i < mAttributeListModel.rowCount(); ++i) {
        const QModelIndex index = mAttributeListModel.index(i);
        const QString key = index.data().toString();
        const QVariant value = index.data(Kishonti::ValueRole);
        if (title == "features") {
            add(featureName(key), !value.isValid() ? dict("DesktopUnknown") :
                dict(value.toBool() ? "Supported" : "NotSupported"));
        } else {
            add(key, value.toString());
        }
    }
}
