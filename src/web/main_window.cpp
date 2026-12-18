// GUI of the cache project (Qt Widgets)
// Every button does what one CLI command does :
//   Create = CREATE   Change mode = MODE   GET / PUT / REMOVE / CLEAR
//   Run workload = REPLAY    Compare = COMPARE (as a chart)
#include "cham/web/main_window.hpp"

#include "cham/adaptive/adaptive_cache.hpp"
#include "cham/core/cache_factory.hpp"
#include "cham/workload/replayer.hpp"
#include "cham/workload/workload_generator.hpp"

#include <QAbstractItemView>
#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTextEdit>
#include <QVBoxLayout>

#include <cstdint>
#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using namespace cham::adaptive;
using namespace cham::core;
using namespace cham::workload;

//////////////////////////////////////////////////////////
static QString nameOf(PolicyType p)
{
    if(p==PolicyType::FIFO)
        return "FIFO";

    if(p==PolicyType::LRU)
        return "LRU";

    if(p==PolicyType::LFU)
        return "LFU";

    return "ADAPTIVE";
}

//////////////////////////////////////////////////////////
// the order of DISPLAY (same words as the CLI)
static QString orderText(PolicyType p)
{
    if(p==PolicyType::FIFO)
        return "insertion order (FIFO), newest first";

    if(p==PolicyType::LRU)
        return "recency order (LRU), most recently used first";

    if(p==PolicyType::LFU)
        return "frequency order (LFU), most frequently used first";

    return "unknown order";
}

//////////////////////////////////////////////////////////
// note of the first row of the table (the other end is always the next victim)
static QString firstNote(PolicyType p)
{
    if(p==PolicyType::FIFO)
        return "newest inserted";

    if(p==PolicyType::LRU)
        return "most recently used";

    if(p==PolicyType::LFU)
        return "most frequently used";

    return "first";
}

//////////////////////////////////////////////////////////
static double percent(const CacheStats &s)
{
    if(s.requests()==0)
        return 0.0;

    return 100.0*static_cast<double>(s.hits)/static_cast<double>(s.requests());
}

//////////////////////////////////////////////////////////
static QString number(uint64_t x)
{
    return QString::number(static_cast<qulonglong>(x));
}

//////////////////////////////////////////////////////////
//                    ChartWidget
//////////////////////////////////////////////////////////
ChartWidget::ChartWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(250);
}

//////////////////////////////////////////////////////////
void ChartWidget::setData(const vector<string> &groups,const vector<string> &series,
                          const vector<vector<double>> &rates)
{
    groups_=groups;
    series_=series;
    rates_=rates;

    update();
}

//////////////////////////////////////////////////////////
void ChartWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const QColor colors[4]={QColor("#4e79a7"),QColor("#f28e2b"),QColor("#e15759"),QColor("#59a14f")};
    int left=45;
    int top=20;
    int plotW=width()-left-15;
    int plotH=height()-top-55;
    int g,s,v,x,y,groupW,barW,barH;
    double value;

    p.fillRect(rect(),QColor("#161b22"));
    p.setPen(QColor("#c9d1d9"));

    if(groups_.empty())
    {
        p.drawText(rect(),Qt::AlignCenter,"Press 'Compare policies' to draw the chart");
        return;
    }

    // y axis : 0 20 40 60 80 100
    for(v=0;v<=100;v+=20)
    {
        y=top+plotH-v*plotH/100;

        p.setPen(QColor("#30363d"));
        p.drawLine(left,y,left+plotW,y);

        p.setPen(QColor("#c9d1d9"));
        p.drawText(QRect(0,y-8,left-6,16),Qt::AlignRight|Qt::AlignVCenter,QString::number(v));
    }

    groupW=plotW/static_cast<int>(groups_.size());
    barW=groupW/(static_cast<int>(series_.size())+1);

    for(g=0;g<static_cast<int>(groups_.size());g++)
    {
        for(s=0;s<static_cast<int>(series_.size());s++)
        {
            value=rates_[g][s];
            barH=static_cast<int>(value*plotH/100);

            x=left+g*groupW+barW/2+s*barW;
            y=top+plotH-barH;

            p.fillRect(x,y,barW-4,barH,colors[s%4]);

            p.setPen(QColor("#c9d1d9"));
            p.drawText(QRect(x-10,y-16,barW+16,14),Qt::AlignCenter,QString::number(value,'f',1));
        }

        p.setPen(QColor("#c9d1d9"));
        p.drawText(QRect(left+g*groupW,top+plotH+6,groupW,18),Qt::AlignCenter,
                   QString::fromStdString(groups_[g]));
    }

    // legend
    for(s=0;s<static_cast<int>(series_.size());s++)
    {
        x=left+s*95;
        y=height()-20;

        p.fillRect(x,y,12,12,colors[s%4]);
        p.setPen(QColor("#c9d1d9"));
        p.drawText(x+18,y+11,QString::fromStdString(series_[s]));
    }
}

//////////////////////////////////////////////////////////
//                    MainWindow
//////////////////////////////////////////////////////////
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    buildUi();
    refresh();
}

//////////////////////////////////////////////////////////
// all the widgets and their places (left : controls, right : what the cache shows)
void MainWindow::buildUi()
{
    QWidget *center=new QWidget(this);
    QHBoxLayout *mainLayout=new QHBoxLayout(center);
    QVBoxLayout *left=new QVBoxLayout();
    QVBoxLayout *right=new QVBoxLayout();

    // ---------- cache settings ----------
    QGroupBox *cacheGroup=new QGroupBox("Cache settings");
    QGridLayout *g1=new QGridLayout(cacheGroup);
    QPushButton *createButton=new QPushButton("Create");
    QPushButton *modeButton=new QPushButton("Change mode");

    capacityBox_=new QSpinBox();
    capacityBox_->setRange(1,1000000);
    capacityBox_->setValue(3);

    policyBox_=new QComboBox();
    policyBox_->addItem("FIFO");
    policyBox_->addItem("LRU");
    policyBox_->addItem("LFU");
    policyBox_->addItem("ADAPTIVE");

    windowBox_=new QSpinBox();
    windowBox_->setRange(1,100000);
    windowBox_->setValue(100);

    intervalBox_=new QSpinBox();
    intervalBox_->setRange(1,100000);
    intervalBox_->setValue(25);

    g1->addWidget(new QLabel("Capacity"),0,0);
    g1->addWidget(capacityBox_,0,1);
    g1->addWidget(new QLabel("Policy"),1,0);
    g1->addWidget(policyBox_,1,1);
    g1->addWidget(new QLabel("Window W (adaptive)"),2,0);
    g1->addWidget(windowBox_,2,1);
    g1->addWidget(new QLabel("Interval E (adaptive)"),3,0);
    g1->addWidget(intervalBox_,3,1);
    g1->addWidget(createButton,4,0);
    g1->addWidget(modeButton,4,1);

    // ---------- commands ----------
    QGroupBox *commandGroup=new QGroupBox("Commands");
    QGridLayout *g2=new QGridLayout(commandGroup);
    QPushButton *getButton=new QPushButton("GET");
    QPushButton *putButton=new QPushButton("PUT");
    QPushButton *removeButton=new QPushButton("REMOVE");
    QPushButton *clearButton=new QPushButton("CLEAR");

    keyEdit_=new QLineEdit();
    valueEdit_=new QLineEdit();

    g2->addWidget(new QLabel("Key"),0,0);
    g2->addWidget(keyEdit_,0,1,1,2);
    g2->addWidget(new QLabel("Value"),1,0);
    g2->addWidget(valueEdit_,1,1,1,2);
    g2->addWidget(getButton,2,0);
    g2->addWidget(putButton,2,1);
    g2->addWidget(removeButton,2,2);
    g2->addWidget(clearButton,3,0,1,3);

    // ---------- workload ----------
    QGroupBox *workloadGroup=new QGroupBox("Workload");
    QGridLayout *g3=new QGridLayout(workloadGroup);
    QPushButton *runButton=new QPushButton("Run workload");
    QPushButton *compareButton=new QPushButton("Compare policies");

    workloadBox_=new QComboBox();
    workloadBox_->addItem("Repeated Hot Set");
    workloadBox_->addItem("Sequential Scan");
    workloadBox_->addItem("Changing Hot Set");

    requestsBox_=new QSpinBox();
    requestsBox_->setRange(1,1000000);
    requestsBox_->setValue(200);

    hotSetBox_=new QSpinBox();
    hotSetBox_->setRange(1,100000);
    hotSetBox_->setValue(5);

    phaseBox_=new QSpinBox();
    phaseBox_->setRange(1,1000000);
    phaseBox_->setValue(50);

    seedBox_=new QSpinBox();
    seedBox_->setRange(0,2000000000);
    seedBox_->setValue(42);

    g3->addWidget(new QLabel("Workload"),0,0);
    g3->addWidget(workloadBox_,0,1);
    g3->addWidget(new QLabel("Requests"),1,0);
    g3->addWidget(requestsBox_,1,1);
    g3->addWidget(new QLabel("Hot set size"),2,0);
    g3->addWidget(hotSetBox_,2,1);
    g3->addWidget(new QLabel("Phase length"),3,0);
    g3->addWidget(phaseBox_,3,1);
    g3->addWidget(new QLabel("Seed"),4,0);
    g3->addWidget(seedBox_,4,1);
    g3->addWidget(runButton,5,0);
    g3->addWidget(compareButton,5,1);

    left->addWidget(cacheGroup);
    left->addWidget(commandGroup);
    left->addWidget(workloadGroup);
    left->addStretch();

    // ---------- right side : the live view ----------
    lastLabel_=new QLabel("Create a cache to start.");
    lastLabel_->setWordWrap(true);

    modeLabel_=new QLabel();
    orderLabel_=new QLabel();
    orderLabel_->setWordWrap(true);
    statsLabel_=new QLabel();
    adaptiveLabel_=new QLabel();

    table_=new QTableWidget();
    table_->setColumnCount(5);
    table_->setHorizontalHeaderLabels(QStringList()<<"#"<<"Key"<<"Value"<<"Freq"<<"Note");
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->verticalHeader()->setVisible(false);
    table_->horizontalHeader()->setStretchLastSection(true);

    chart_=new ChartWidget();

    log_=new QTextEdit();
    log_->setReadOnly(true);
    log_->setMaximumHeight(170);

    right->addWidget(lastLabel_);
    right->addWidget(modeLabel_);
    right->addWidget(orderLabel_);
    right->addWidget(statsLabel_);
    right->addWidget(adaptiveLabel_);
    right->addWidget(table_,2);
    right->addWidget(chart_,2);
    right->addWidget(log_,1);

    mainLayout->addLayout(left,0);
    mainLayout->addLayout(right,1);

    setCentralWidget(center);
    setWindowTitle("Adaptive Cache Simulator");
    resize(1100,820);

    setStyleSheet("QWidget{background:#0d1117;color:#c9d1d9;}"
                  "QGroupBox{border:1px solid #30363d;margin-top:8px;padding-top:8px;}"
                  "QGroupBox::title{subcontrol-origin:margin;left:8px;}"
                  "QPushButton{background:#238636;color:white;padding:5px;border-radius:3px;}"
                  "QLineEdit,QSpinBox,QComboBox,QTextEdit,QTableWidget{background:#161b22;}");

    connect(createButton,SIGNAL(clicked()),this,SLOT(onCreate()));
    connect(modeButton,SIGNAL(clicked()),this,SLOT(onMode()));
    connect(getButton,SIGNAL(clicked()),this,SLOT(onGet()));
    connect(putButton,SIGNAL(clicked()),this,SLOT(onPut()));
    connect(removeButton,SIGNAL(clicked()),this,SLOT(onRemove()));
    connect(clearButton,SIGNAL(clicked()),this,SLOT(onClear()));
    connect(runButton,SIGNAL(clicked()),this,SLOT(onRunWorkload()));
    connect(compareButton,SIGNAL(clicked()),this,SLOT(onCompare()));
}

//////////////////////////////////////////////////////////
// redraws the labels and the table from the real cache (live view)
void MainWindow::refresh()
{
    vector<Entry> entries;
    vector<FreqEntry> freq;
    PolicyType shown;
    AdaptiveCache *adaptive;
    LfuCache *lfu;
    QString note;
    size_t i;

    if(!cache_)
    {
        modeLabel_->setText("No cache yet.");
        orderLabel_->setText("");
        statsLabel_->setText("");
        adaptiveLabel_->setText("");
        table_->setRowCount(0);
        return;
    }

    entries=cache_->snapshot();
    shown=cache_->policy();
    adaptive=dynamic_cast<AdaptiveCache*>(cache_.get());

    modeLabel_->setText("Mode: "+nameOf(shown)+"     Cache ("+QString::number(cache_->size())
                        +"/"+QString::number(cache_->capacity())+")");

    // for ADAPTIVE the order is the one of the policy that is really used
    if(adaptive!=nullptr)
    {
        shown=adaptive->activePolicy();
        modeLabel_->setText(modeLabel_->text()+"     (active: "+nameOf(shown)+")");
    }

    orderLabel_->setText("Order: "+orderText(shown)+"; the last entry is evicted next");

    statsLabel_->setText("Hits: "+number(cache_->stats().hits)
                         +"     Misses: "+number(cache_->stats().misses)
                         +"     Evictions: "+number(cache_->stats().evictions)
                         +"     Hit rate: "+QString::number(percent(cache_->stats()),'f',2)+"%");

    if(adaptive!=nullptr)
        adaptiveLabel_->setText("Active policy: "+nameOf(adaptive->activePolicy())
                                +"     Policy changes: "+number(adaptive->switches())
                                +"     Evaluations: "+number(adaptive->evaluations())
                                +"     GETs: "+number(adaptive->gets())
                                +"     (W="+QString::number(adaptive->config().windowSize)
                                +", E="+QString::number(adaptive->config().interval)+")");
    else
        adaptiveLabel_->setText("");

    lfu=dynamic_cast<LfuCache*>(cache_.get());
    if(lfu!=nullptr)
        freq=lfu->frequencySnapshot();      // same order as snapshot()

    table_->setRowCount(static_cast<int>(entries.size()));

    for(i=0;i<entries.size();i++)
    {
        note="";
        if(i==0)
            note=firstNote(shown);
        if(i==entries.size()-1)
            note=(i==0) ? firstNote(shown)+" / next victim" : QString("next victim");

        table_->setItem(static_cast<int>(i),0,new QTableWidgetItem(QString::number(i+1)));
        table_->setItem(static_cast<int>(i),1,new QTableWidgetItem(QString::fromStdString(entries[i].key)));
        table_->setItem(static_cast<int>(i),2,new QTableWidgetItem(QString::fromStdString(entries[i].value)));

        if(lfu!=nullptr)
            table_->setItem(static_cast<int>(i),3,new QTableWidgetItem(number(freq[i].frequency)));
        else
            table_->setItem(static_cast<int>(i),3,new QTableWidgetItem("-"));

        table_->setItem(static_cast<int>(i),4,new QTableWidgetItem(note));

        if(i==entries.size()-1)             // the entry that goes out next
        {
            int c;

            for(c=0;c<5;c++)
                table_->item(static_cast<int>(i),c)->setBackground(QColor("#5a1e1e"));
        }
    }
}

//////////////////////////////////////////////////////////
void MainWindow::setLast(const QString &text,const QString &color)
{
    lastLabel_->setText(text);
    lastLabel_->setStyleSheet("font-weight:bold;color:"+color+";");
}

//////////////////////////////////////////////////////////
// wrong input or an exception : message box + red line + log
void MainWindow::showError(const QString &message)
{
    setLast("Error: "+message,"#f85149");
    addLog("Error: "+message);

    QMessageBox::warning(this,"Error",message);
}

//////////////////////////////////////////////////////////
void MainWindow::addLog(const QString &text)
{
    log_->append(text);
}

//////////////////////////////////////////////////////////
bool MainWindow::needCache()
{
    if(!cache_)
    {
        showError("Create a cache first.");
        return false;
    }

    return true;
}

//////////////////////////////////////////////////////////
// key and value are one word (the same rule as the CLI and the workload file)
bool MainWindow::readWord(QLineEdit *edit,const QString &name,string &out)
{
    QString text=edit->text().trimmed();
    int i;

    if(text.isEmpty())
    {
        showError(name+" must not be empty.");
        return false;
    }

    for(i=0;i<text.size();i++)
        if(text[i].isSpace())
        {
            showError(name+" must be one word (no spaces).");
            return false;
        }

    out=text.toStdString();
    return true;
}

//////////////////////////////////////////////////////////
PolicyType MainWindow::selectedPolicy() const
{
    int i=policyBox_->currentIndex();

    if(i==0)
        return PolicyType::FIFO;

    if(i==1)
        return PolicyType::LRU;

    if(i==2)
        return PolicyType::LFU;

    return PolicyType::ADAPTIVE;
}

//////////////////////////////////////////////////////////
AdaptiveConfig MainWindow::selectedConfig() const
{
    AdaptiveConfig config;

    config.windowSize=static_cast<size_t>(windowBox_->value());
    config.interval=static_cast<size_t>(intervalBox_->value());

    return config;
}

//////////////////////////////////////////////////////////
// a new empty cache of any policy (ADAPTIVE uses W and E from the window)
unique_ptr<ICache> MainWindow::makeCache(PolicyType policy,size_t capacity) const
{
    if(policy==PolicyType::ADAPTIVE)
        return make_unique<AdaptiveCache>(capacity,selectedConfig());

    return CacheFactory::create(policy,capacity);
}

//////////////////////////////////////////////////////////
// every policy change of the adaptive cache is written in the log
void MainWindow::installCallback()
{
    AdaptiveCache *adaptive=dynamic_cast<AdaptiveCache*>(cache_.get());

    if(adaptive==nullptr)
        return;

    adaptive->setSwitchCallback([this](PolicyType from,PolicyType to,const EvaluationResult &r)
    {
        addLog("Policy change: "+nameOf(from)+" -> "+nameOf(to)
               +"   (shadow FIFO hits="+number(r.fifo.hits)
               +", shadow LRU hits="+number(r.lru.hits)+")");
    });
}

//////////////////////////////////////////////////////////
// the same three workloads as in the CLI (GENERATE) with the same writes
vector<Request> MainWindow::makeRequests(int workload) const
{
    size_t count=static_cast<size_t>(requestsBox_->value());
    size_t hot=static_cast<size_t>(hotSetBox_->value());
    size_t phase=static_cast<size_t>(phaseBox_->value());
    uint64_t seed=static_cast<uint64_t>(seedBox_->value());

    if(workload==0)
        return WorkloadGenerator::repeatedHotSetWithWrites(count,hot,seed);

    if(workload==1)
        return WorkloadGenerator::hotSetScanHotSetWithWrites(count,hot,seed);

    return WorkloadGenerator::changingHotSetWithWrites(count,hot,phase,seed);
}

//////////////////////////////////////////////////////////
// runs ONE request of a workload on the main cache and describes what happened
// (HIT / MISS / EVICTION), the same words as the buttons GET, PUT and REMOVE
QString MainWindow::applyRequest(const Request &r)
{
    QString key=QString::fromStdString(r.key);

    if(r.op==Request::Op::GET)
    {
        if(cache_->get(r.key))
            return "GET "+key+"  ->  HIT";

        return "GET "+key+"  ->  MISS";
    }

    if(r.op==Request::Op::PUT)
    {
        PutResult result=cache_->put(r.key,r.value);

        if(result.evictedKey)
            return "PUT "+key+"  ->  inserted   |   EVICTION: "+QString::fromStdString(*result.evictedKey);

        if(result.inserted)
            return "PUT "+key+"  ->  inserted";

        return "PUT "+key+"  ->  value updated";
    }

    if(cache_->remove(r.key))
        return "REMOVE "+key+"  ->  removed (not an eviction)";

    return "REMOVE "+key+"  ->  not found";
}

//////////////////////////////////////////////////////////
//                    buttons
//////////////////////////////////////////////////////////
// CREATE : capacity is checked by CacheFactory::checkedCapacity
void MainWindow::onCreate()
{
    size_t capacity;

    try
    {
        capacity=CacheFactory::checkedCapacity(capacityBox_->value());
        cache_=makeCache(selectedPolicy(),capacity);        // old cache stays if this throws
    }
    catch(const exception &e)
    {
        showError(QString::fromUtf8(e.what()));
        return;
    }

    installCallback();

    setLast("Cache created successfully ("+nameOf(selectedPolicy())+", capacity "
            +QString::number(capacity)+").","#58a6ff");
    addLog("CREATE "+QString::number(capacity)+" "+nameOf(selectedPolicy()));

    refresh();
}

//////////////////////////////////////////////////////////
// MODE : entries, their order and the statistics are kept
void MainWindow::onMode()
{
    PolicyType target=selectedPolicy();
    unique_ptr<ICache> fresh;

    if(!needCache())
        return;

    if(target==cache_->policy())
    {
        setLast("Cache is already using this policy.","#d29922");
        return;
    }

    try
    {
        if(target==PolicyType::ADAPTIVE)
        {
            unique_ptr<AdaptiveCache> adaptive=make_unique<AdaptiveCache>(cache_->capacity(),selectedConfig());

            adaptive->adoptState(*cache_);
            fresh=std::move(adaptive);
        }
        else
            fresh=CacheFactory::convert(*cache_,target);

        cache_=std::move(fresh);
    }
    catch(const exception &e)
    {
        showError(QString::fromUtf8(e.what()));
        return;
    }

    installCallback();

    setLast("Policy changed successfully to "+nameOf(target)+".","#58a6ff");
    addLog("MODE "+nameOf(target));

    refresh();
}

//////////////////////////////////////////////////////////
void MainWindow::onGet()
{
    string key;
    optional<string> value;

    if(!needCache())
        return;

    if(!readWord(keyEdit_,"Key",key))
        return;

    try
    {
        value=cache_->get(key);
    }
    catch(const exception &e)
    {
        showError(QString::fromUtf8(e.what()));
        return;
    }

    if(value)
        setLast("GET "+QString::fromStdString(key)+"  ->  HIT   (value = "
                +QString::fromStdString(*value)+")","#3fb950");
    else
        setLast("GET "+QString::fromStdString(key)+"  ->  MISS   (NOT FOUND)","#f85149");

    addLog(lastLabel_->text());
    refresh();
}

//////////////////////////////////////////////////////////
void MainWindow::onPut()
{
    string key;
    string value;
    PutResult result;

    if(!needCache())
        return;

    if(!readWord(keyEdit_,"Key",key))
        return;

    if(!readWord(valueEdit_,"Value",value))
        return;

    try
    {
        result=cache_->put(key,value);
    }
    catch(const exception &e)
    {
        showError(QString::fromUtf8(e.what()));
        return;
    }

    if(result.evictedKey)
        setLast("PUT "+QString::fromStdString(key)+"  ->  inserted   |   EVICTION: "
                +QString::fromStdString(*result.evictedKey),"#d29922");
    else if(result.inserted)
        setLast("PUT "+QString::fromStdString(key)+"  ->  inserted","#58a6ff");
    else
        setLast("PUT "+QString::fromStdString(key)+"  ->  value updated","#58a6ff");

    addLog(lastLabel_->text());
    refresh();
}

//////////////////////////////////////////////////////////
void MainWindow::onRemove()
{
    string key;
    bool removed=false;

    if(!needCache())
        return;

    if(!readWord(keyEdit_,"Key",key))
        return;

    try
    {
        removed=cache_->remove(key);
    }
    catch(const exception &e)
    {
        showError(QString::fromUtf8(e.what()));
        return;
    }

    if(removed)
        setLast("REMOVE "+QString::fromStdString(key)+"  ->  removed (not an eviction)","#58a6ff");
    else
        setLast("REMOVE "+QString::fromStdString(key)+"  ->  not found","#d29922");

    addLog(lastLabel_->text());
    refresh();
}

//////////////////////////////////////////////////////////
void MainWindow::onClear()
{
    if(!needCache())
        return;

    cache_->clear();

    setLast("Cache cleared (statistics reset).","#58a6ff");
    addLog("CLEAR");

    refresh();
}

//////////////////////////////////////////////////////////
// REPLAY : the workload runs on the real cache, the numbers are only of this run
void MainWindow::onRunWorkload()
{
    vector<Request> requests;
    CacheStats before;
    CacheStats after;
    CacheStats run;
    QString line;
    size_t i;
    const size_t kMaxTrace=300;

    if(!needCache())
        return;

    try
    {
        requests=makeRequests(workloadBox_->currentIndex());

        before=cache_->stats();

        // the same work as Replayer::run, but every request is shown in the log
        // (HIT / MISS / EVICTION); only the first kMaxTrace lines are written
        for(i=0;i<requests.size();i++)
        {
            line=applyRequest(requests[i]);

            if(i<kMaxTrace)
                addLog("#"+QString::number(i+1)+"  "+line);
            else if(i==kMaxTrace)
                addLog("... (the trace shows the first "+QString::number(kMaxTrace)
                       +" requests only, the numbers below count all of them)");
        }

        after=cache_->stats();
    }
    catch(const exception &e)
    {
        showError(QString::fromUtf8(e.what()));
        refresh();
        return;
    }

    run.hits=after.hits-before.hits;
    run.misses=after.misses-before.misses;
    run.evictions=after.evictions-before.evictions;

    setLast("Workload '"+workloadBox_->currentText()+"' finished: "
            +QString::number(requests.size())+" requests, hits "+number(run.hits)
            +", misses "+number(run.misses)+", evictions "+number(run.evictions)
            +", hit rate "+QString::number(percent(run),'f',2)+"%","#58a6ff");

    addLog(lastLabel_->text());
    refresh();
}

//////////////////////////////////////////////////////////
// COMPARE : every policy runs on its own new cache (the main cache is not touched),
// the chart shows the hit rate of the real runs
void MainWindow::onCompare()
{
    vector<string> groups;
    vector<string> series;
    vector<vector<double>> rates;
    vector<double> row;
    vector<Request> requests;
    PolicyType policies[4]={PolicyType::FIFO,PolicyType::LRU,PolicyType::LFU,PolicyType::ADAPTIVE};
    unique_ptr<ICache> test;
    AdaptiveCache *adaptive;
    QString line;
    size_t capacity;
    int g,s;

    groups.push_back("Repeated Hot Set");
    groups.push_back("Sequential Scan");
    groups.push_back("Changing Hot Set");

    series.push_back("FIFO");
    series.push_back("LRU");
    series.push_back("LFU");
    series.push_back("ADAPTIVE");

    try
    {
        capacity=CacheFactory::checkedCapacity(capacityBox_->value());

        for(g=0;g<3;g++)
        {
            requests=makeRequests(g);
            row.clear();
            line=QString::fromStdString(groups[g])+":";

            for(s=0;s<4;s++)
            {
                test=makeCache(policies[s],capacity);
                Replayer::run(*test,requests);

                row.push_back(percent(test->stats()));
                line+="   "+nameOf(policies[s])+" "+QString::number(row[s],'f',2)+"%";

                adaptive=dynamic_cast<AdaptiveCache*>(test.get());
                if(adaptive!=nullptr)
                    line+=" (changes: "+number(adaptive->switches())+")";
            }

            rates.push_back(row);
            addLog(line);
        }
    }
    catch(const exception &e)
    {
        showError(QString::fromUtf8(e.what()));
        return;
    }

    chart_->setData(groups,series,rates);

    setLast("Comparison completed (capacity "+QString::number(capacity)+", "
            +QString::number(requestsBox_->value())+" requests, seed "
            +QString::number(seedBox_->value())+").","#58a6ff");
}
