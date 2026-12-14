// Check whether the header file has already been included.
#ifndef MAINWINDOW_H

// Define the header guard to prevent multiple inclusion.
#define MAINWINDOW_H

// ================= HEADER FILES =================

#include <QMainWindow>  // Provides the main application window.
#include <QVector>      // Provides dynamic arrays for storing data.
#include <QString>      // Provides Qt's string data type.
#include <QWidget>      // Provides the base class for GUI components.
#include <QJsonObject>  // Stores structured account data in JSON format.

// ================= FORWARD DECLARATIONS =================

// Forward declarations reduce unnecessary header dependencies.

class QLabel;          // Used to display text and financial information.
class QPushButton;     // Used to create clickable buttons.
class QTableWidget;    // Used to display data in rows and columns.
class QComboBox;       // Used to create drop-down selection menus.
class QDoubleSpinBox;  // Used to accept numeric input.
class QTimer;          // Used to update stock prices periodically.

// ================= CANDLE STRUCTURE =================

// Groups four price values into a single candlestick record.
struct Candle {

    double open;   // Opening price at the beginning of the interval.
    double high;   // Highest price during the interval.
    double low;    // Lowest price during the interval.
    double close;  // Closing price at the end of the interval.

}; // End of Candle structure.

// ================= STOCK STRUCTURE =================

// Stores all information related to an individual company stock.
struct Stock {

    QString symbol;  // Stores the stock symbol, such as AAPL.

    QString name;    // Stores the company name, such as Apple.

    double price;    // Stores the current simulated stock price.

    int shares = 0;  // Stores owned shares, initially zero.

    double averageCost = 0;  // Stores the weighted average buying price.

    double previousPrice = 0; // Stores the previous market price.

    // Dynamic array that stores the stock's candlestick history.
    // QVector allows candles to be added and removed dynamically.
    QVector<Candle> candles;

}; // End of Stock structure.

// ================= ORDER STRUCTURE =================

// Stores information about an automated trading order.
struct Order {

    QString symbol;  // Identifies the stock associated with the order.

    QString type;    // Stores order type, such as Limit Buy or Stop Loss.

    double trigger;  // Stores the price that activates the order.

    int quantity;    // Stores the number of shares to buy or sell.

    bool active = true; // Indicates whether the order is still pending.

}; // End of Order structure.

// ================= PRICE CHART CLASS =================

// Inherits QWidget to create a custom candlestick chart.
// This demonstrates the OOP concept of inheritance.
class PriceChart : public QWidget {

    // Enables Qt's meta-object features, including signals and slots.
    Q_OBJECT

    // Public members can be accessed from outside the class.
public:

    // Constructor initializes the chart widget.
    // explicit prevents unwanted implicit conversions.
    // parent identifies the widget responsible for its ownership.
    // nullptr means no parent is supplied by default.
    explicit PriceChart(QWidget *parent = nullptr);

    // Receives and updates candlestick history.
    // const prevents modification of the original values.
    // Reference (&) avoids unnecessary copying of the argument.
    void setCandles(const QVector<Candle> &values);

    // Updates the company name displayed above the chart.
    void setStockName(const QString &name);

    // Updates the current stock price displayed on the chart.
    void setCurrentPrice(double price);

    // Protected members are accessible within this class
    // and classes derived from it.
protected:

    // Draws the candlestick chart using Qt painting operations.
    // Qt automatically calls this function when repainting is needed.
    // override demonstrates runtime polymorphism.
    void paintEvent(QPaintEvent *event) override;

    // Private members cannot normally be accessed directly
    // from unrelated classes. This demonstrates encapsulation.
private:

    // Dynamic array containing the candles displayed on the chart.
    QVector<Candle> candles;

    // Stores the displayed company name.
    // "Stock" is the default name.
    QString stockName = "Stock";

    // Stores the current displayed stock price.
    double currentPrice = 0;

}; // End of PriceChart class.

// ================= MAIN WINDOW CLASS =================

// Inherits QMainWindow to create the main trading application.
// Inheritance allows us to reuse Qt's window functionality.
class MainWindow : public QMainWindow {

    // Enables Qt's meta-object system and signals/slots functionality.
    Q_OBJECT

    // Public functions can be accessed from outside the class.
public:

    // Constructor creates the trading dashboard.
    // loggedInUsername identifies the authenticated trader.
    // const reference avoids unnecessary copying of the username.
    // parent specifies the parent widget, if one exists.
    explicit MainWindow(
        const QString &loggedInUsername,
        QWidget *parent = nullptr
        );

    // ================= PRIVATE SLOTS =================

    // Slots are functions that can respond to Qt signals.
    // For example, clicking BUY calls the buyStock() slot.
private slots:

    // Updates stock prices using random price changes.
    // Also processes pending orders and updates the interface.
    void updateMarket();

    // Purchases shares after checking available balance.
    void buyStock();

    // Sells shares after checking available share quantity.
    void sellStock();

    // Creates a new automated trading order.
    void placeOrder();

    // Marks the selected trading order as inactive.
    void cancelOrder();

    // Saves portfolio information to a local backup file.
    void savePortfolio();

    // Loads previously saved portfolio information.
    void loadPortfolio();

    // ================= PRIVATE DATA MEMBERS =================

    // Private members protect internal trading data from direct access.
    // This is an example of encapsulation in OOP.
private:

    // Dynamic array containing all available company stocks.
    // DSA concept: Dynamic array.
    QVector<Stock> stocks;

    // Dynamic array containing automated trading orders.
    // QVector is useful because orders can be added dynamically.
    QVector<Order> orders;

    // Initial virtual cash balance for a new trader.
    double balance = 100000.0;

    // Stores accumulated profit or loss from completed sales.
    double realizedPL = 0.0;

    // Stores the username of the currently authenticated trader.
    // Used to identify the correct account in SQLite.
    QString loggedInUsername;

    // ================= MARKET TIMER =================

    // Pointer to the timer responsible for automatic market updates.
    // nullptr indicates that the timer has not yet been created.
    QTimer *marketTimer = nullptr;

    // ================= DASHBOARD LABELS =================

    // Displays the trader's available cash balance.
    QLabel *balanceLabel;

    // Displays profit or loss from completed sales.
    QLabel *realizedLabel;

    // Displays profit or loss on currently owned shares.
    QLabel *unrealizedLabel;

    // Displays combined realized and unrealized profit or loss.
    QLabel *totalPLLabel;

    // Displays the current market value of all owned shares.
    QLabel *portfolioValueLabel;

    // Displays total account equity (cash + portfolio value).
    QLabel *equityLabel;

    // Displays the percentage return on the initial investment.
    QLabel *returnLabel;

    // ================= TRADING INPUT CONTROLS =================

    // Drop-down menu used to select a company stock.
    QComboBox *stockCombo;

    // Drop-down menu used to select the automated order type.
    QComboBox *orderTypeCombo;

    // Numeric input used to select the number of shares.
    // The interface configures it to accept whole quantities.
    QDoubleSpinBox *quantitySpin;

    // Numeric input used to enter an order's trigger price.
    QDoubleSpinBox *triggerSpin;

    // ================= DATA TABLES =================

    // Displays company symbols, names and current market prices.
    QTableWidget *marketTable;

    // Displays owned shares, average costs and profit or loss.
    QTableWidget *portfolioTable;

    // Displays pending and inactive automated trading orders.
    QTableWidget *orderTable;

    // Displays previous transactions and trading activity.
    QTableWidget *historyTable;

    // Originally used for the fictional trading leaderboard.
    // Now reused to display the personal trading performance report.
    QTableWidget *leaderboardTable;

    // ================= CANDLESTICK CHART =================

    // Pointer to our custom PriceChart object.
    // Displays the selected company's price movement.
    PriceChart *chart;

    // ================= INTERFACE FUNCTIONS =================

    // Creates the graphical interface, including buttons,
    // labels, tables, layouts and trading controls.
    void buildInterface();

    // Refreshes market, portfolio and order tables.
    // Also updates the selected company's chart.
    void refreshTables();

    // Recalculates and displays balance, equity,
    // profit, loss, return and trading performance.
    void updateDashboard();

    // Records a transaction message in the history table.
    // const reference avoids copying the message.
    // success determines whether activity is shown in green or red.
    // true is the default argument.
    void addHistory(
        const QString &message,
        bool success = true
        );

    // ================= FINANCIAL CALCULATIONS =================

    // Calculates the total market value of owned shares.
    // Formula: Sum of current price multiplied by owned shares.
    // const means this function does not modify the object's state.
    double marketValue() const;

    // Calculates profit or loss on currently owned shares.
    // Formula: Sum of (current price - average cost) multiplied by shares.
    double unrealizedProfit() const;

    // ================= SQLITE DATABASE FUNCTIONS =================

    // Saves the current trader's account information to SQLite.
    // Uses the logged-in username to identify the account.
    void saveAccountData();

    // Retrieves previously saved account information from SQLite.
    void loadAccountData();

    // ================= JSON FUNCTIONS =================

    // Converts account information into a JSON object.
    // Includes balance, stocks, orders and transaction history.
    // This process is called serialization.
    QJsonObject accountDataToJson() const;

    // Restores account information from a JSON object.
    // This process is called deserialization.
    void accountDataFromJson(const QJsonObject &data);

}; // End of MainWindow class.

// Ends the header guard started by #ifndef.
#endif
