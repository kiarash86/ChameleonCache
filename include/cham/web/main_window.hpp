// GUI of the cache project (Qt Widgets) : the main window and the chart widget
#ifndef CHAM_GUI_MAIN_WINDOW_HPP
#define CHAM_GUI_MAIN_WINDOW_HPP

#include "cham/adaptive/adaptive_config.hpp"
#include "cham/core/ICache.hpp"
#include "cham/workload/request.hpp"

#include <QMainWindow>
#include <QString>
#include <QWidget>

#include <memory>
#include <string>
#include <vector>

class QComboBox;
class QLabel;
class QLineEdit;
class QSpinBox;
class QTableWidget;
class QTextEdit;

//////////////////////////////////////////////////////////
// bar chart : one group for every workload, one bar for every policy
// the numbers are hit rates (0..100) taken from real runs of the program
class ChartWidget : public QWidget
{
    private:
        std::vector<std::string> groups_;
        std::vector<std::string> series_;
        std::vector<std::vector<double>> rates_;     // rates_[group][series]

    protected:
        void paintEvent(QPaintEvent *event) override;

    public:
        explicit ChartWidget(QWidget *parent=nullptr);

        void setData(const std::vector<std::string> &groups,
                     const std::vector<std::string> &series,
                     const std::vector<std::vector<double>> &rates);
};

//////////////////////////////////////////////////////////
// The window owns the real cache (like cache_ in CommandHandler) and
// every button does the same thing as one CLI command.
class MainWindow : public QMainWindow
{
    Q_OBJECT

    private:
        std::unique_ptr<cham::core::ICache> cache_;

        // settings (CREATE, MODE)
        QSpinBox *capacityBox_;
        QComboBox *policyBox_;
        QSpinBox *windowBox_;
        QSpinBox *intervalBox_;

        // commands (GET, PUT, REMOVE, CLEAR)
        QLineEdit *keyEdit_;
        QLineEdit *valueEdit_;

        // workload (REPLAY, COMPARE)
        QComboBox *workloadBox_;
        QSpinBox *requestsBox_;
        QSpinBox *hotSetBox_;
        QSpinBox *phaseBox_;
        QSpinBox *seedBox_;

        // what the user sees
        QLabel *lastLabel_;
        QLabel *modeLabel_;
        QLabel *orderLabel_;
        QLabel *statsLabel_;
        QLabel *adaptiveLabel_;
        QTableWidget *table_;
        ChartWidget *chart_;
        QTextEdit *log_;

        void buildUi();
        void refresh();
        void setLast(const QString &text,const QString &color);
        void showError(const QString &message);
        void addLog(const QString &text);
        bool needCache();
        bool readWord(QLineEdit *edit,const QString &name,std::string &out);

        cham::core::PolicyType selectedPolicy() const;
        cham::adaptive::AdaptiveConfig selectedConfig() const;
        std::unique_ptr<cham::core::ICache> makeCache(cham::core::PolicyType policy,
                                                      std::size_t capacity) const;
        void installCallback();
        std::vector<cham::workload::Request> makeRequests(int workload) const;
        QString applyRequest(const cham::workload::Request &request);

    private slots:
        void onCreate();
        void onMode();
        void onGet();
        void onPut();
        void onRemove();
        void onClear();
        void onRunWorkload();
        void onCompare();

    public:
        explicit MainWindow(QWidget *parent=nullptr);
};

#endif
