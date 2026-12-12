/*
 * Copyright (c) 2005-2025, Kishonti Ltd
 * SPDX-License-Identifier: BSD-3-Clause
 * This file is part of GFXBench. See the top-level LICENSE file for details.
 */
#include "ApiSelector.h"
#include "ApiModel.h"
#include "ui_ApiSelector.h"
#include "Dictionary.h"
#include <QLabel>

#include <MainWindow.h>

//////////////////////////////////////////////////////////////////////////////////////////////////
//
//							APISELECTOR CLASS
//
//////////////////////////////////////////////////////////////////////////////////////////////////

/*---------------------------------------------------------------------------------------
	Constructor / destructor
---------------------------------------------------------------------------------------*/

ApiSelector::ApiSelector(BenchmarkService* benchMarkService, QtUI::MainWindow *mainWindow, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ApiSelector),
	m_BenchMarkService(benchMarkService),
	m_MainWindow(mainWindow)
{
    ui->setupUi(this);

    m_apiLabel = new QLabel(this);
    m_deviceLabel = new QLabel(this);
    for (QLabel *label : {m_apiLabel, m_deviceLabel}) {
        label->setStyleSheet("color: #2a5674; font-size: 15px; font-weight: bold;");
        label->setWordWrap(true);
    }
    m_deviceLabel->setContentsMargins(0, 6, 0, 0);
    m_scrollWidget = new DeviceSelectorScrollWidget(this);
    m_apiscrollWidget = new DeviceSelectorScrollWidget(this);
    layout()->addWidget(m_apiLabel);
    layout()->addWidget(m_apiscrollWidget);
    layout()->addWidget(m_deviceLabel);
    layout()->addWidget(m_scrollWidget);
    localize();

    m_fixRenderApi = tfw::ApiDefinition::NOT_DEFINED;
}

ApiSelector::~ApiSelector()
{
    delete ui;
}

/*--------------------------------------------------------------------
	Public functions
--------------------------------------------------------------------*/

void ApiSelector::localize()
{
    m_apiLabel->setText(QtUI::dict("DesktopSelectApi"));
    m_deviceLabel->setText(QtUI::dict("DesktopSelectDevice"));
    m_apiscrollWidget->setAccessibleName(m_apiLabel->text());
    m_scrollWidget->setAccessibleName(m_deviceLabel->text());
}

void ApiSelector::onShow()
{
    show();
}

void ApiSelector::setModel(QAbstractItemModel *model)
{
    m_scrollWidget->setModel(model);
	m_scrollWidget->setApiCollectedCallback(this);
	connect(model, SIGNAL(dataChanged(const QModelIndex &, const QModelIndex &)), this, SLOT(dataChanged(const QModelIndex&, const QModelIndex&)));
	connect(model, SIGNAL(modelReset()), this, SLOT(modelReset()));
}

QString ApiSelector::getApiAndDevice()
{
	return "";
}

void ApiSelector::dataChanged(const QModelIndex &topleft, const QModelIndex &bottomRight)
{
	
}

/*------------------------------------------------------------------------------------
	Public slots
------------------------------------------------------------------------------------*/

void ApiSelector::modelReset()
{
	
}

void ApiSelector::setFixRenderApi(tfw::ApiDefinition::Type renderApi)
{
	m_fixRenderApi = renderApi;
}

void ApiSelector::onApiSelected(const QModelIndex&, const QModelIndex&)
{
	tfw::ApiDefinition::Type selectedApi =  m_apimodel->selectedApi();
	selectApi(selectedApi);
}

void ApiSelector::delayedRestart()
{
	m_timer.stop();
	disconnect(&m_timer);
	selectApi(m_apimodel->selectedApi());
}

/*---------------------------------------------------------------------------------------
	Private functions
---------------------------------------------------------------------------------------*/

void ApiSelector::onApiCollected()
{
#ifdef COMPUBENCH
	auto apis = m_scrollWidget->allComputeApi();
	m_apimodel = new ApiModel(apis);
#else
	auto apis = m_scrollWidget->allRenderApi();
	m_apimodel = new ApiModel(apis);
#endif
	
	auto index = m_apimodel->index(0, 0);
	m_apimodel->setData(index, true, Qt::CheckStateRole);

	m_apiscrollWidget->setModel(m_apimodel);
	m_apiscrollWidget->modelReset();
	connect(m_apimodel, SIGNAL(dataChanged(const QModelIndex&, const QModelIndex&)), this, SLOT(onApiSelected(const QModelIndex&, const QModelIndex&)));
	
	// delayed refresh
	connect(&m_timer, SIGNAL(timeout()), this, SLOT(delayedRestart()));
	m_timer.start(20);
}


void ApiSelector::selectApi(tfw::ApiDefinition::Type api)
{
	m_BenchMarkService->stop();

	try
	{
#ifdef COMPUBENCH
	m_BenchMarkService->start(m_fixRenderApi, api);
#else
	m_BenchMarkService->start(api);
#endif
	}
	catch (...)
	{ }

	m_MainWindow->setBenchmarkService(m_BenchMarkService);
}
