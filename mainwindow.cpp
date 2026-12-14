#include "mainwindow.h"  // Provides declarations of MainWindow, PriceChart and trading structures
#include <QTimer>  // Schedules periodic market updates
#include <QScrollArea>  // Allows the dashboard to scroll
#include <QFrame>  // Provides frame styles
#include <QSizePolicy>  // Controls how widgets resize
#include <QApplication>  // Provides the GUI application and event loop
#include <QHeaderView>  // Controls table column and row headers
#include <QLabel>  // Displays text and financial values
#include <QPushButton>  // Creates clickable buttons
#include <QTableWidget>  // Displays data in rows and columns
#include <QComboBox>  // Provides drop-down selection
#include <QDoubleSpinBox>  // Accepts numeric input
#include <QVBoxLayout>  // Arranges widgets vertically
#include <QHBoxLayout>  // Arranges widgets horizontally
#include <QGridLayout>  // Arranges widgets in rows and columns
#include <QGroupBox>  // Groups related controls
#include <QPainter>  // Draws candlestick graphics
#include <QPainterPath>  // Provides drawing paths (available to the chart code)
#include <QPaintEvent>  // Defines widget painting events
#include <QFile>  // Reads and writes backup files
#include <QTextStream>  // Reads and writes text in files
#include <QMessageBox>  // Displays warnings and confirmations
#include <QRandomGenerator>  // Generates random simulated price changes
#include <QDateTime>  // Gets transaction timestamps
#include <QAbstractItemView>  // Provides table selection and editing options
#include <QColor>  // Represents display colors
#include <QTableWidgetItem>  // Represents an individual table cell
#include <QBrush>  // Provides brushes for display styling
#include <QFont>  // Controls text appearance
#include <QList>  // Stores the list of tables to configure
#include <algorithm>  // Provides std::find_if for linear searching
#include <QSqlQuery>  // Executes parameterized SQLite queries
#include <QSqlError>  // Provides database error information
#include <QJsonArray>  // Stores lists in JSON
#include <QJsonObject>  // Stores named JSON fields
#include <QJsonDocument>  // Converts JSON to and from text
#include <QCryptographicHash>  // Creates hashed per-user backup filenames
#include <QDebug>  // Reports diagnostic warnings
#include <QVariant>  // Stores optional trade profit values
#include <QRegularExpression>  // Recognizes executed trade messages

// COLORS
const QString GREEN = "#20C878";  // Define the green color for gains and successful actions
const QString RED = "#FF5555";  // Define the red color for losses and rejected actions

// ================= CANDLESTICK CHART =================

PriceChart::PriceChart(QWidget *parent)  // Initializes the custom chart widget
    : QWidget(parent)  // Initialize the inherited QWidget with its parent
{  // Begin the function or scope body
    setMinimumHeight(270);  // Set the minimum widget height
}  // End the current scope

void PriceChart::setCandles(const QVector<Candle> &values)  // Receives candle history for the chart
{  // Begin the function or scope body
    candles = values;  // Copy the supplied candle history into the chart widget
    update();  // Schedule a repaint so the new chart data appears
}  // End the current scope

void PriceChart::setStockName(const QString &name)  // Receives the selected stock name
{  // Begin the function or scope body
    stockName = name;  // Store the company name for the chart title
    update();  // Schedule a repaint so the new chart data appears
}  // End the current scope

void PriceChart::setCurrentPrice(double price)  // Receives the latest stock price
{  // Begin the function or scope body
    currentPrice = price;  // Store the latest price for the chart label
    update();  // Schedule a repaint so the new chart data appears
}  // End the current scope

void PriceChart::paintEvent(QPaintEvent *)  // Draws the chart when Qt requests a repaint
{  // Begin the function or scope body
    QPainter p(this);  // Create a painter targeting this widget
    p.setRenderHint(QPainter::Antialiasing);  // Smooth drawing edges for better visual quality

    p.fillRect(rect(), QColor("#17212b"));  // Fill a rectangle with the selected color

    p.setPen(Qt::white);  // Choose the color and style of the drawing pen
    p.setFont(QFont("Arial", 11, QFont::Bold));  // Choose the font for chart labels
    p.drawText(15, 22, stockName + " - CANDLESTICK CHART");  // Draw the specified text at the requested position

    p.setPen(QColor("#29b6f6"));  // Choose the color and style of the drawing pen
    p.setFont(QFont("Arial", 15, QFont::Bold));  // Choose the font for chart labels
    p.drawText(15, 47,  // Draw the specified text at the requested position
               "$ " + QString::number(currentPrice, 'f', 2));  // Supply the text or message used by the preceding function call

    if (candles.isEmpty()) {  // Check whether chart data is unavailable before accessing the first candle
        p.setPen(Qt::white);  // Choose the color and style of the drawing pen
        p.drawText(rect(), Qt::AlignCenter,  // Draw the specified text at the requested position
                   "Waiting for market data...");  // Supply the text or message used by the preceding function call
        return;  // Stop this function early because no further processing is needed
    }  // End the current scope

    double minPrice = candles.first().low;  // Start the price-range minimum with the first candle low
    double maxPrice = candles.first().high;  // Start the price-range maximum with the first candle high

    for (const Candle &c : candles) {  // Traverse the candle history for drawing or serialization
        minPrice = qMin(minPrice, c.low);  // Keep the lowest low encountered during traversal
        maxPrice = qMax(maxPrice, c.high);  // Keep the highest high encountered during traversal
    }  // End the current scope

    if (maxPrice == minPrice) {  // Check for a flat price range to avoid division by zero
        maxPrice += 1;  // Expand the upper bound to avoid a zero price range
        minPrice -= 1;  // Expand the lower bound to avoid division by zero
    }  // End the current scope

    int left = 65;  // Reserve 65 pixels on the left for price labels
    int right = width() - 20;  // Reserve a 20-pixel right margin
    int top = 75;  // Reserve the top area for the title and current price
    int bottom = height() - 25;  // Reserve bottom space for the chart legend

    auto priceToY = [&](double price) {  // Define a lambda converting prices into vertical screen coordinates
        return bottom -  // Invert the vertical coordinate because screen Y increases downward
               (price - minPrice) /  // Measure the price relative to the minimum
                   (maxPrice - minPrice) *  // Normalize the price to the full displayed price range
                   (bottom - top);  // Scale the normalized value to the chart height
    };  // End this block, initializer or function call

    // GRID
    p.setPen(QPen(QColor("#354653"), 1, Qt::DashLine));  // Choose the color and style of the drawing pen

    for (int i = 0; i < 5; i++) {  // Repeat the following operation for each loop iteration
        int y = top + i * (bottom - top) / 4;  // Calculate the vertical position of the next grid line
        p.drawLine(left, y, right, y);  // Draw a line between the given coordinates
    }  // End the current scope

    double spacing =  // Declare the horizontal space allotted to one candle
        double(right - left) / candles.size();  // Divide the chart width equally among candles

    int candleWidth = qMax(3, int(spacing * 0.60));  // Use 60% of each slot for the candle body, with a minimum width of 3 pixels

    for (int i = 0; i < candles.size(); i++) {  // Traverse the candle history for drawing or serialization

        const Candle &c = candles[i];  // Read the candle at this index by reference without copying it

        int x = left + int((i + 0.5) * spacing);  // Calculate the horizontal center of this candle slot

        int openY = int(priceToY(c.open));  // Convert the open price to its vertical pixel coordinate
        int closeY = int(priceToY(c.close));  // Convert the close price to its vertical pixel coordinate
        int highY = int(priceToY(c.high));  // Convert the high price to its vertical pixel coordinate
        int lowY = int(priceToY(c.low));  // Convert the low price to its vertical pixel coordinate

        bool bullish = c.close >= c.open;  // Identify a rising or unchanged candle

        QColor candleColor =  // Prepare the color used to display the current result or candle
            bullish ? QColor(GREEN) : QColor(RED);  // Choose green for a non-falling candle and red for a falling candle

        // HIGH-LOW WICK
        p.setPen(QPen(candleColor, 2));  // Choose the color and style of the drawing pen
        p.drawLine(x, highY, x, lowY);  // Draw a line between the given coordinates

        // OPEN-CLOSE BODY
        int bodyTop = qMin(openY, closeY);  // Find the upper screen coordinate of the candle body
        int bodyHeight = qAbs(closeY - openY);  // Compute the absolute height between open and close

        if (bodyHeight < 2)  // Check (bodyHeight < 2) before carrying out the following action
            bodyHeight = 2;  // Keep even a flat candle visible with a two-pixel body

        QRect body(  // Construct the rectangle representing the candle body
            x - candleWidth / 2,  // Center the candle rectangle on its horizontal slot
            bodyTop,  // Use the upper pixel coordinate of the candle body
            candleWidth,  // Use the calculated candle width
            bodyHeight  // Use the calculated candle height
            );  // End this block, initializer or function call

        p.fillRect(body, candleColor);  // Fill a rectangle with the selected color
        p.setPen(QPen(candleColor, 1));  // Choose the color and style of the drawing pen
        p.drawRect(body);  // Draw the rectangle outline
    }  // End the current scope

    p.setPen(Qt::white);  // Choose the color and style of the drawing pen
    p.setFont(QFont("Arial", 9));  // Choose the font for chart labels

    p.drawText(5, top + 5,  // Draw the specified text at the requested position
               QString::number(maxPrice, 'f', 2));  // Format the numeric value as text, using the specified decimal precision

    p.drawText(5, bottom,  // Draw the specified text at the requested position
               QString::number(minPrice, 'f', 2));  // Format the numeric value as text, using the specified decimal precision

    p.setPen(QColor(GREEN));  // Choose the color and style of the drawing pen
    p.drawText(left, height() - 5, "GREEN = PRICE UP");  // Draw the specified text at the requested position

    p.setPen(QColor(RED));  // Choose the color and style of the drawing pen
    p.drawText(right - 110, height() - 5, "RED = PRICE DOWN");  // Draw the specified text at the requested position
}  // End the current scope

// ================= MAIN WINDOW =================

MainWindow::MainWindow(const QString &loggedInUsername, QWidget *parent)  // Initializes the trader dashboard and timer
    : QMainWindow(parent), loggedInUsername(loggedInUsername)  // Initialize the base window and store the authenticated username
{  // Begin the function or scope body
    setWindowTitle("Stock Trading Simulator");  // Set the text shown in the window title bar
    resize(1440, 950);  // Set the initial window dimensions
    setMinimumSize(1050, 700);  // Set the smallest permitted window size

    stocks = {  // Initialize the five supported companies and their simulated prices
        {"AAPL", "Apple Inc.", 190.0},  // Add the AAPL stock with its company name and starting simulated price
        {"TSLA", "Tesla Inc.", 250.0},  // Add the TSLA stock with its company name and starting simulated price
        {"MSFT", "Microsoft", 420.0},  // Add the MSFT stock with its company name and starting simulated price
        {"AMZN", "Amazon", 180.0},  // Add the AMZN stock with its company name and starting simulated price
        {"GOOGL", "Google", 170.0}  // Add the GOOGL stock with its company name and starting simulated price
    };  // End this block, initializer or function call

    for (auto &s : stocks) {  // Traverse the stock records one at a time
        s.previousPrice = s.price;  // Remember the old price for comparison with the next price
        s.candles.append({  // Append a record to the collection
            s.price, s.price, s.price, s.price  // Initialize all four OHLC prices to the starting stock price
        });  // End this block, initializer or function call
    }  // End the current scope

    buildInterface();  // Create all interface widgets before loading saved account data
    loadAccountData();  // Restore the authenticated trader’s saved account information
    refreshTables();  // Refresh displayed market, portfolio, order and chart information
    updateDashboard();  // Recalculate and display the account totals and performance statistics

    marketTimer = new QTimer(this);  // Create QTimer — schedules periodic market updates

    connect(marketTimer, &QTimer::timeout,  // Connect a Qt signal to the function or lambda that should handle it
            this, &MainWindow::updateMarket);  // Use this window as receiver and call updateMarket when the signal is emitted

    marketTimer->start(3000);  // Start the market timer with a 3000 millisecond (3 second) interval
}  // End the current scope

// ================= INTERFACE =================

void MainWindow::buildInterface()  // Creates the dashboard widgets and connects their events
{  // Begin the function or scope body
    // The whole interface is placed inside a scroll area.
    // This prevents sections from being squeezed on smaller screens.
    QScrollArea *scrollArea = new QScrollArea(this);  // Create QScrollArea — allows the dashboard to scroll
    scrollArea->setWidgetResizable(true);  // Allow the scroll area content to resize
    scrollArea->setFrameShape(QFrame::NoFrame);  // Select the scroll area frame style
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);  // Show a horizontal scrollbar when needed
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);  // Show a vertical scrollbar when needed
    setCentralWidget(scrollArea);  // Install the scroll area as the main window content

    QWidget *page = new QWidget();  // Create QWidget — create the required QWidget object
    page->setObjectName("mainPage");  // Assign an object name for identification and stylesheet selectors
    scrollArea->setWidget(page);  // Install the content widget in the scroll area

    QVBoxLayout *mainLayout = new QVBoxLayout(page);  // Create QVBoxLayout — arranges widgets vertically
    mainLayout->setContentsMargins(18, 16, 18, 18);  // Set the inner margins of the layout
    mainLayout->setSpacing(14);  // Set the gap between layout items

    QLabel *title = new QLabel("STOCK TRADING SIMULATOR");  // Create QLabel — displays text and financial values
    title->setObjectName("pageTitle");  // Assign an object name for identification and stylesheet selectors
    title->setMinimumHeight(42);  // Set the minimum widget height
    QHBoxLayout *topBar = new QHBoxLayout();  // Create QHBoxLayout — arranges widgets horizontally
    topBar->setSpacing(14);  // Set the gap between layout items
    topBar->addWidget(title);  // Add the widget to the layout at the specified position
    topBar->addStretch(1);  // Add flexible empty space to push later widgets to the right
    QLabel *avatar = new QLabel(QStringLiteral("●"));  // Create QLabel — displays text and financial values
    avatar->setStyleSheet("color:#20C878;font-size:24px;");  // Apply Qt stylesheet rules to control appearance
    topBar->addWidget(avatar);  // Add the widget to the layout at the specified position
    QVBoxLayout *profile = new QVBoxLayout();  // Create QVBoxLayout — arranges widgets vertically
    profile->setSpacing(2);  // Set the gap between layout items
    QLabel *userLabel = new QLabel(loggedInUsername);  // Create QLabel — displays text and financial values
    userLabel->setTextFormat(Qt::PlainText);  // Choose plain text display rather than interpreting markup
    userLabel->setStyleSheet("color:#FFFFFF;font-size:15px;font-weight:bold;");  // Apply Qt stylesheet rules to control appearance
    QLabel *onlineLabel = new QLabel("Online");  // Create QLabel — displays text and financial values
    onlineLabel->setStyleSheet("color:#20C878;font-size:12px;");  // Apply Qt stylesheet rules to control appearance
    profile->addWidget(userLabel);  // Add the widget to the layout at the specified position
    profile->addWidget(onlineLabel);  // Add the widget to the layout at the specified position
    topBar->addLayout(profile);  // Nest the child layout inside the parent layout
    QPushButton *logoutButton = new QPushButton("LOG OUT");  // Create QPushButton — creates clickable buttons
    logoutButton->setFixedSize(110, 38);  // Keep the widget at a fixed width and height
    logoutButton->setCursor(Qt::PointingHandCursor);  // Show a pointing-hand cursor over the button
    logoutButton->setStyleSheet(  // Apply Qt stylesheet rules to control appearance
        "QPushButton{background:#C93636;color:white;font-weight:bold;"  // Define appearance settings in this part of the Qt stylesheet
        "border-radius:6px;border:0;padding:0px;}"  // Define appearance settings in this part of the Qt stylesheet
        "QPushButton:hover{background:#E74C3C;}"  // Define appearance settings in this part of the Qt stylesheet
        "QPushButton:pressed{background:#991B1B;}");  // Define appearance settings in this part of the Qt stylesheet
    topBar->addWidget(logoutButton);  // Add the widget to the layout at the specified position
    mainLayout->addLayout(topBar);  // Nest the child layout inside the parent layout
    connect(logoutButton, &QPushButton::clicked, this, [this]() {  // Connect a Qt signal to the function or lambda that should handle it
        saveAccountData();  // Persist the current account state in SQLite
        close();  // Close the file or window as appropriate
    });  // End this block, initializer or function call

    // ACCOUNT DASHBOARD
    QGroupBox *dashboardBox = new QGroupBox("ACCOUNT DASHBOARD");  // Create QGroupBox — groups related controls
    QGridLayout *dashboard = new QGridLayout(dashboardBox);  // Create QGridLayout — arranges widgets in rows and columns
    dashboard->setContentsMargins(16, 22, 16, 16);  // Set the inner margins of the layout
    dashboard->setHorizontalSpacing(24);  // Set the horizontal spacing between grid cells
    dashboard->setVerticalSpacing(12);  // Set the vertical spacing between grid cells

    balanceLabel = new QLabel();  // Create QLabel — displays text and financial values
    realizedLabel = new QLabel();  // Create QLabel — displays text and financial values
    unrealizedLabel = new QLabel();  // Create QLabel — displays text and financial values
    totalPLLabel = new QLabel();  // Create QLabel — displays text and financial values
    portfolioValueLabel = new QLabel();  // Create QLabel — displays text and financial values
    equityLabel = new QLabel();  // Create QLabel — displays text and financial values
    returnLabel = new QLabel();  // Create QLabel — displays text and financial values

    dashboard->addWidget(new QLabel("Available Balance"), 0, 0);  // Create QLabel — displays text and financial values
    dashboard->addWidget(balanceLabel, 0, 1);  // Add the widget to the layout at the specified position
    dashboard->addWidget(new QLabel("Realized P/L"), 0, 2);  // Create QLabel — displays text and financial values
    dashboard->addWidget(realizedLabel, 0, 3);  // Add the widget to the layout at the specified position

    dashboard->addWidget(new QLabel("Unrealized P/L"), 1, 0);  // Create QLabel — displays text and financial values
    dashboard->addWidget(unrealizedLabel, 1, 1);  // Add the widget to the layout at the specified position
    dashboard->addWidget(new QLabel("Total P/L"), 1, 2);  // Create QLabel — displays text and financial values
    dashboard->addWidget(totalPLLabel, 1, 3);  // Add the widget to the layout at the specified position

    dashboard->addWidget(new QLabel("Portfolio Value"), 2, 0);  // Create QLabel — displays text and financial values
    dashboard->addWidget(portfolioValueLabel, 2, 1);  // Add the widget to the layout at the specified position
    dashboard->addWidget(new QLabel("Account Equity"), 2, 2);  // Create QLabel — displays text and financial values
    dashboard->addWidget(equityLabel, 2, 3);  // Add the widget to the layout at the specified position

    dashboard->addWidget(new QLabel("Total Return"), 3, 0);  // Create QLabel — displays text and financial values
    dashboard->addWidget(returnLabel, 3, 1);  // Add the widget to the layout at the specified position
    dashboard->setColumnStretch(1, 1);  // Assign relative extra width to this grid column
    dashboard->setColumnStretch(3, 1);  // Assign relative extra width to this grid column
    dashboardBox->setMinimumHeight(155);  // Set the minimum widget height
    mainLayout->addWidget(dashboardBox);  // Add the widget to the layout at the specified position

    // TRADING CONTROLS
    QGroupBox *tradeBox = new QGroupBox("TRADING CONTROLS");  // Create QGroupBox — groups related controls
    QGridLayout *tradeLayout = new QGridLayout(tradeBox);  // Create QGridLayout — arranges widgets in rows and columns
    tradeLayout->setContentsMargins(16, 22, 16, 16);  // Set the inner margins of the layout
    tradeLayout->setHorizontalSpacing(12);  // Set the horizontal spacing between grid cells
    tradeLayout->setVerticalSpacing(10);  // Set the vertical spacing between grid cells

    stockCombo = new QComboBox();  // Create QComboBox — provides drop-down selection
    for (const auto &s : stocks)  // Traverse the stock records one at a time
        stockCombo->addItem(s.symbol + " - " + s.name);  // Add a choice to the stock drop-down

    quantitySpin = new QDoubleSpinBox();  // Create QDoubleSpinBox — accepts numeric input
    quantitySpin->setRange(1, 100000);  // Restrict accepted numeric input to the specified range
    quantitySpin->setDecimals(0);  // Set the number of displayed decimal places
    quantitySpin->setValue(1);  // Set the initial numeric input value

    QPushButton *buyButton = new QPushButton("BUY");  // Create QPushButton — creates clickable buttons
    QPushButton *sellButton = new QPushButton("SELL");  // Create QPushButton — creates clickable buttons

    buyButton->setObjectName("buyButton");  // Assign an object name for identification and stylesheet selectors
    sellButton->setObjectName("sellButton");  // Assign an object name for identification and stylesheet selectors

    tradeLayout->addWidget(new QLabel("Company"), 0, 0);  // Create QLabel — displays text and financial values
    tradeLayout->addWidget(stockCombo, 0, 1);  // Add the widget to the layout at the specified position
    tradeLayout->addWidget(new QLabel("Quantity"), 0, 2);  // Create QLabel — displays text and financial values
    tradeLayout->addWidget(quantitySpin, 0, 3);  // Add the widget to the layout at the specified position
    tradeLayout->addWidget(buyButton, 0, 4);  // Add the widget to the layout at the specified position
    tradeLayout->addWidget(sellButton, 0, 5);  // Add the widget to the layout at the specified position
    tradeLayout->setColumnStretch(1, 2);  // Assign relative extra width to this grid column
    tradeLayout->setColumnStretch(3, 1);  // Assign relative extra width to this grid column
    tradeLayout->setColumnStretch(4, 1);  // Assign relative extra width to this grid column
    tradeLayout->setColumnStretch(5, 1);  // Assign relative extra width to this grid column
    tradeBox->setMinimumHeight(100);  // Set the minimum widget height
    mainLayout->addWidget(tradeBox);  // Add the widget to the layout at the specified position

    connect(buyButton, &QPushButton::clicked,  // Connect a Qt signal to the function or lambda that should handle it
            this, &MainWindow::buyStock);  // Use this window as receiver and call buyStock when the signal is emitted
    connect(sellButton, &QPushButton::clicked,  // Connect a Qt signal to the function or lambda that should handle it
            this, &MainWindow::sellStock);  // Use this window as receiver and call sellStock when the signal is emitted

    // LIVE STOCK MARKET
    QLabel *marketTitle = new QLabel("LIVE STOCK MARKET");  // Create QLabel — displays text and financial values
    marketTitle->setObjectName("sectionTitle");  // Assign an object name for identification and stylesheet selectors
    mainLayout->addWidget(marketTitle);  // Add the widget to the layout at the specified position

    marketTable = new QTableWidget(0, 3);  // Create QTableWidget — displays data in rows and columns
    marketTable->setHorizontalHeaderLabels({"Symbol", "Company", "Market Price"});  // Set the table column headings
    marketTable->setMinimumHeight(205);  // Set the minimum widget height
    marketTable->setMaximumHeight(245);  // Set the maximum widget height
    mainLayout->addWidget(marketTable);  // Add the widget to the layout at the specified position

    // CANDLESTICK CHART
    QLabel *chartTitle = new QLabel("COMPANY PRICE CHART");  // Create QLabel — displays text and financial values
    chartTitle->setObjectName("sectionTitle");  // Assign an object name for identification and stylesheet selectors
    mainLayout->addWidget(chartTitle);  // Add the widget to the layout at the specified position

    chart = new PriceChart();  // Create PriceChart — create the required PriceChart object
    chart->setMinimumHeight(390);  // Set the minimum widget height
    chart->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);  // Control how the widget expands in its layout
    mainLayout->addWidget(chart);  // Add the widget to the layout at the specified position

    // PORTFOLIO
    QLabel *portfolioTitle = new QLabel("MY PORTFOLIO");  // Create QLabel — displays text and financial values
    portfolioTitle->setObjectName("sectionTitle");  // Assign an object name for identification and stylesheet selectors
    mainLayout->addWidget(portfolioTitle);  // Add the widget to the layout at the specified position

    portfolioTable = new QTableWidget(0, 5);  // Create QTableWidget — displays data in rows and columns
    portfolioTable->setHorizontalHeaderLabels(  // Set the table column headings
        {"Symbol", "Shares", "Average Cost", "Market Price", "Profit / Loss"});  // Supply the list of column headings or available order types
    portfolioTable->setMinimumHeight(150);  // Set the minimum widget height
    portfolioTable->setMaximumHeight(210);  // Set the maximum widget height
    mainLayout->addWidget(portfolioTable);  // Add the widget to the layout at the specified position

    // ORDER MANAGEMENT
    QGroupBox *orderBox = new QGroupBox("ORDER MANAGEMENT");  // Create QGroupBox — groups related controls
    QGridLayout *orderLayout = new QGridLayout(orderBox);  // Create QGridLayout — arranges widgets in rows and columns
    orderLayout->setContentsMargins(16, 22, 16, 16);  // Set the inner margins of the layout
    orderLayout->setHorizontalSpacing(12);  // Set the horizontal spacing between grid cells

    orderTypeCombo = new QComboBox();  // Create QComboBox — provides drop-down selection
    orderTypeCombo->addItems(  // Populate the drop-down with available choices
        {"Limit Buy", "Limit Sell", "Stop Loss", "Take Profit"});  // Supply the list of column headings or available order types

    triggerSpin = new QDoubleSpinBox();  // Create QDoubleSpinBox — accepts numeric input
    triggerSpin->setRange(0.01, 1000000);  // Restrict accepted numeric input to the specified range
    triggerSpin->setDecimals(2);  // Set the number of displayed decimal places
    triggerSpin->setValue(190);  // Set the initial numeric input value

    QPushButton *placeButton = new QPushButton("PLACE ORDER");  // Create QPushButton — creates clickable buttons
    QPushButton *cancelButton = new QPushButton("CANCEL SELECTED");  // Create QPushButton — creates clickable buttons
    placeButton->setObjectName("buyButton");  // Assign an object name for identification and stylesheet selectors
    cancelButton->setObjectName("sellButton");  // Assign an object name for identification and stylesheet selectors

    orderLayout->addWidget(new QLabel("Order Type"), 0, 0);  // Create QLabel — displays text and financial values
    orderLayout->addWidget(orderTypeCombo, 0, 1);  // Add the widget to the layout at the specified position
    orderLayout->addWidget(new QLabel("Trigger Price"), 0, 2);  // Create QLabel — displays text and financial values
    orderLayout->addWidget(triggerSpin, 0, 3);  // Add the widget to the layout at the specified position
    orderLayout->addWidget(placeButton, 0, 4);  // Add the widget to the layout at the specified position
    orderLayout->addWidget(cancelButton, 0, 5);  // Add the widget to the layout at the specified position
    orderLayout->setColumnStretch(1, 1);  // Assign relative extra width to this grid column
    orderLayout->setColumnStretch(3, 1);  // Assign relative extra width to this grid column
    orderLayout->setColumnStretch(4, 1);  // Assign relative extra width to this grid column
    orderLayout->setColumnStretch(5, 1);  // Assign relative extra width to this grid column
    mainLayout->addWidget(orderBox);  // Add the widget to the layout at the specified position

    orderTable = new QTableWidget(0, 5);  // Create QTableWidget — displays data in rows and columns
    orderTable->setHorizontalHeaderLabels(  // Set the table column headings
        {"Stock", "Order Type", "Trigger Price", "Quantity", "Status"});  // Supply the list of column headings or available order types
    orderTable->setMinimumHeight(150);  // Set the minimum widget height
    orderTable->setMaximumHeight(210);  // Set the maximum widget height
    mainLayout->addWidget(orderTable);  // Add the widget to the layout at the specified position

    connect(placeButton, &QPushButton::clicked,  // Connect a Qt signal to the function or lambda that should handle it
            this, &MainWindow::placeOrder);  // Use this window as receiver and call placeOrder when the signal is emitted
    connect(cancelButton, &QPushButton::clicked,  // Connect a Qt signal to the function or lambda that should handle it
            this, &MainWindow::cancelOrder);  // Use this window as receiver and call cancelOrder when the signal is emitted

    // TRANSACTION HISTORY
    QLabel *historyTitle = new QLabel("TRANSACTION HISTORY");  // Create QLabel — displays text and financial values
    historyTitle->setObjectName("sectionTitle");  // Assign an object name for identification and stylesheet selectors
    mainLayout->addWidget(historyTitle);  // Add the widget to the layout at the specified position

    historyTable = new QTableWidget(0, 2);  // Create QTableWidget — displays data in rows and columns
    historyTable->setHorizontalHeaderLabels({"Time", "Transaction"});  // Set the table column headings
    historyTable->setMinimumHeight(160);  // Set the minimum widget height
    historyTable->setMaximumHeight(230);  // Set the maximum widget height
    mainLayout->addWidget(historyTable);  // Add the widget to the layout at the specified position

    // PERSONAL TRADING PERFORMANCE REPORT
    QLabel *reportTitle = new QLabel("PERSONAL TRADING PERFORMANCE REPORT");  // Create QLabel — displays text and financial values
    reportTitle->setObjectName("sectionTitle");  // Assign an object name for identification and stylesheet selectors
    mainLayout->addWidget(reportTitle);  // Add the widget to the layout at the specified position

    QLabel *reportNote = new QLabel("Win rate uses recorded sell results. Older trades without individual profit data are shown separately.");  // Create QLabel — displays text and financial values
    reportNote->setWordWrap(true);  // Control whether long text wraps to another line
    mainLayout->addWidget(reportNote);  // Add the widget to the layout at the specified position

    // Reuse the existing table member to avoid changing mainwindow.h.
    leaderboardTable = new QTableWidget(9, 2);  // Create QTableWidget — displays data in rows and columns
    leaderboardTable->setHorizontalHeaderLabels({"Performance metric", "Your result"});  // Set the table column headings
    leaderboardTable->setMinimumHeight(370);  // Set the minimum widget height
    mainLayout->addWidget(leaderboardTable);  // Add the widget to the layout at the specified position

    // MARKET AND PORTFOLIO BUTTONS
    QHBoxLayout *buttonLayout = new QHBoxLayout();  // Create QHBoxLayout — arranges widgets horizontally
    buttonLayout->setSpacing(12);  // Set the gap between layout items

    QPushButton *startButton = new QPushButton("START MARKET");  // Create QPushButton — creates clickable buttons
    QPushButton *pauseButton = new QPushButton("PAUSE MARKET");  // Create QPushButton — creates clickable buttons
    QPushButton *saveButton = new QPushButton("SAVE PORTFOLIO");  // Create QPushButton — creates clickable buttons
    QPushButton *loadButton = new QPushButton("LOAD PORTFOLIO");  // Create QPushButton — creates clickable buttons

    startButton->setObjectName("buyButton");  // Assign an object name for identification and stylesheet selectors
    pauseButton->setObjectName("sellButton");  // Assign an object name for identification and stylesheet selectors
    saveButton->setObjectName("buyButton");  // Assign an object name for identification and stylesheet selectors
    loadButton->setObjectName("neutralButton");  // Assign an object name for identification and stylesheet selectors

    buttonLayout->addWidget(startButton);  // Add the widget to the layout at the specified position
    buttonLayout->addWidget(pauseButton);  // Add the widget to the layout at the specified position
    buttonLayout->addWidget(saveButton);  // Add the widget to the layout at the specified position
    buttonLayout->addWidget(loadButton);  // Add the widget to the layout at the specified position
    mainLayout->addLayout(buttonLayout);  // Nest the child layout inside the parent layout

    connect(startButton, &QPushButton::clicked,  // Connect a Qt signal to the function or lambda that should handle it
            this, [this]() { marketTimer->start(3000); });  // Use a lambda capturing this window to handle the button event
    connect(pauseButton, &QPushButton::clicked,  // Connect a Qt signal to the function or lambda that should handle it
            this, [this]() { marketTimer->stop(); });  // Use a lambda capturing this window to handle the button event
    connect(saveButton, &QPushButton::clicked,  // Connect a Qt signal to the function or lambda that should handle it
            this, &MainWindow::savePortfolio);  // Use this window as receiver and call savePortfolio when the signal is emitted
    connect(loadButton, &QPushButton::clicked,  // Connect a Qt signal to the function or lambda that should handle it
            this, &MainWindow::loadPortfolio);  // Use this window as receiver and call loadPortfolio when the signal is emitted

    // UPDATE THE CHART WHEN THE USER SELECTS A DIFFERENT COMPANY
    connect(stockCombo,  // Connect a Qt signal to the function or lambda that should handle it
            QOverload<int>::of(&QComboBox::currentIndexChanged),  // Select the integer overload of the stock-selection change signal
            this,  // Specify this window as the receiver of the Qt signal
            [this](int index) {  // Define a callback that can access the current window members
                if (index >= 0 && index < stocks.size()) {  // Ensure the selected stock index is valid before updating the chart
                    chart->setStockName(  // Update the chart title to identify the selected company
                        stocks[index].symbol + " - " + stocks[index].name);  // Supply the selected stock data to the preceding operation
                    chart->setCurrentPrice(stocks[index].price);  // Display the selected stock current simulated price
                    chart->setCandles(stocks[index].candles);  // Pass the selected stock candle history to the chart
                }  // End the current scope
            });  // End this block, initializer or function call

    // GLOBAL DARK TRADING THEME
    setStyleSheet(  // Apply Qt stylesheet rules to control appearance
        "QMainWindow, QWidget#mainPage { background:#17212b; color:#e8eef5; }"  // Define appearance settings in this part of the Qt stylesheet
        "QLabel { color:#e8eef5; font-size:13px; }"  // Define appearance settings in this part of the Qt stylesheet
        "QLabel#pageTitle { color:#29b6f6; font-size:27px; font-weight:800; }"  // Define appearance settings in this part of the Qt stylesheet
        "QLabel#sectionTitle { color:#8fc9ed; font-size:15px; "  // Define appearance settings in this part of the Qt stylesheet
        "font-weight:700; padding-top:5px; }"  // Define appearance settings in this part of the Qt stylesheet
        "QGroupBox { color:#29b6f6; font-size:14px; font-weight:700; "  // Define appearance settings in this part of the Qt stylesheet
        "border:1px solid #405466; border-radius:7px; margin-top:10px; "  // Define appearance settings in this part of the Qt stylesheet
        "padding:8px; }"  // Define appearance settings in this part of the Qt stylesheet
        "QGroupBox::title { subcontrol-origin:margin; left:12px; padding:0 5px; }"  // Define appearance settings in this part of the Qt stylesheet
        "QPushButton { background:#34495e; color:white; font-weight:700; "  // Define appearance settings in this part of the Qt stylesheet
        "padding:10px 12px; border:0; border-radius:5px; min-height:20px; }"  // Define appearance settings in this part of the Qt stylesheet
        "QPushButton:hover { background:#49677f; }"  // Define appearance settings in this part of the Qt stylesheet
        "QPushButton#buyButton { background:#16834a; }"  // Define appearance settings in this part of the Qt stylesheet
        "QPushButton#buyButton:hover { background:#20a65f; }"  // Define appearance settings in this part of the Qt stylesheet
        "QPushButton#sellButton { background:#c93636; }"  // Define appearance settings in this part of the Qt stylesheet
        "QPushButton#sellButton:hover { background:#e74c3c; }"  // Define appearance settings in this part of the Qt stylesheet
        "QPushButton#neutralButton { background:#34495e; }"  // Define appearance settings in this part of the Qt stylesheet
        "QTableWidget { background:#202d39; color:#e8eef5; "  // Define appearance settings in this part of the Qt stylesheet
        "gridline-color:#405466; alternate-background-color:#263746; "  // Define appearance settings in this part of the Qt stylesheet
        "selection-background-color:#245a7b; selection-color:white; "  // Define appearance settings in this part of the Qt stylesheet
        "border:1px solid #405466; border-radius:5px; }"  // Define appearance settings in this part of the Qt stylesheet
        "QHeaderView::section { background:#30485c; color:white; "  // Define appearance settings in this part of the Qt stylesheet
        "padding:9px; border:0; font-weight:700; }"  // Define appearance settings in this part of the Qt stylesheet
        "QComboBox, QDoubleSpinBox { background:#263746; color:white; "  // Define appearance settings in this part of the Qt stylesheet
        "padding:7px; border:1px solid #526779; border-radius:4px; "  // Define appearance settings in this part of the Qt stylesheet
        "min-height:22px; }"  // Define appearance settings in this part of the Qt stylesheet
        "QScrollArea { border:0; }"  // Define appearance settings in this part of the Qt stylesheet
        "QScrollBar:vertical { background:#1b2732; width:13px; margin:0; }"  // Define appearance settings in this part of the Qt stylesheet
        "QScrollBar::handle:vertical { background:#526779; border-radius:5px; "  // Define appearance settings in this part of the Qt stylesheet
        "min-height:30px; }"  // Define appearance settings in this part of the Qt stylesheet
        );  // End this block, initializer or function call

    // Consistent, readable table sizing.
    QList<QTableWidget*> tables = {  // Collect all table pointers for uniform configuration
        marketTable, portfolioTable, orderTable,  // Include these tables in the common configuration list
        historyTable, leaderboardTable  // Include these tables in the common configuration list
    };  // End this block, initializer or function call

    for (QTableWidget *table : tables) {  // Apply consistent settings to each table
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);  // Make table columns resize to fill available space
        table->verticalHeader()->setVisible(false);  // Control whether the widget or header is visible
        table->verticalHeader()->setDefaultSectionSize(34);  // Set the default table row height
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);  // Prevent direct editing of displayed trading records
        table->setSelectionBehavior(QAbstractItemView::SelectRows);  // Select entire rows rather than individual cells
        table->setSelectionMode(QAbstractItemView::SingleSelection);  // Allow one selected row at a time
        table->setAlternatingRowColors(true);  // Alternate row colors for readability
        table->setWordWrap(false);  // Control whether long text wraps to another line
        table->setShowGrid(true);  // Show grid lines between table cells
    }  // End the current scope
}  // End the current scope

// ================= MARKET UPDATE =================

void MainWindow::updateMarket()  // Updates simulated prices, candles and pending orders
{  // Begin the function or scope body
    for (auto &s : stocks) {  // Traverse the stock records one at a time

        double openPrice = s.price;  // Use the previous price as this candle opening price
        s.previousPrice = s.price;  // Remember the old price for comparison with the next price

        int randomValue =  // Declare the variable for the random price movement
            QRandomGenerator::global()->bounded(2001);  // Generate a random integer from 0 through 2000

        double change = (randomValue - 1000) / 10000.0;  // Convert the random integer into a change between -10% and +10%

        s.price *= (1.0 + change);  // Apply the percentage change to the current stock price
        s.price = qMax(0.01, s.price);  // Prevent the stock price from dropping below one cent

        Candle candle;  // Create a record for the new OHLC candle
        candle.open = openPrice;  // Store the price at the start of this interval
        candle.close = s.price;  // Store the updated price as the closing price

        // Small simulated intraperiod high and low
        double extraHigh =  // Declare the additional simulated movement above the higher price
            QRandomGenerator::global()->bounded(100) / 10000.0;  // Generate an extra simulated movement from 0 to 0.99%

        double extraLow =  // Declare the additional simulated movement below the lower price
            QRandomGenerator::global()->bounded(100) / 10000.0;  // Generate an extra simulated movement from 0 to 0.99%

        candle.high = qMax(openPrice, s.price) *  // Calculate the high from the larger of the open and close prices
                      (1.0 + extraHigh);  // Increase the base high by the simulated extra movement

        candle.low = qMin(openPrice, s.price) *  // Calculate the low from the smaller of the open and close prices
                     (1.0 - extraLow);  // Decrease the base low by the simulated extra movement

        s.candles.append(candle);  // Append the newest candle to the dynamic array

        if (s.candles.size() > 50)  // Check whether the chart exceeds its 50-candle limit
            s.candles.removeFirst();  // Remove the oldest candle using FIFO behavior
    }  // End the current scope

    // PROCESS PENDING ORDERS
    for (auto &o : orders) {  // Traverse the order records one at a time

        if (!o.active)  // Check whether the order has already been processed or cancelled
            continue;  // Skip this record and move to the next loop iteration

        auto it = std::find_if(  // Start a linear search to locate the matching stock
            stocks.begin(), stocks.end(),  // Search the entire stock vector from beginning to end
            [&](const Stock &s) {  // Define a search predicate that captures local variables by reference
                return s.symbol == o.symbol;  // Match a stock symbol to the pending order symbol
            }  // End the current scope
            );  // End this block, initializer or function call

        if (it == stocks.end())  // Check whether the linear search failed to find a matching stock
            continue;  // Skip this record and move to the next loop iteration

        bool triggered = false;  // Assume the order condition is not yet satisfied

        if (o.type == "Limit Buy" && it->price <= o.trigger)  // Check the Limit Buy order against its configured trigger price
            triggered = true;  // Mark the order price condition as satisfied

        if (o.type == "Limit Sell" && it->price >= o.trigger)  // Check the Limit Sell order against its configured trigger price
            triggered = true;  // Mark the order price condition as satisfied

        if (o.type == "Stop Loss" && it->price <= o.trigger)  // Check the Stop Loss order against its configured trigger price
            triggered = true;  // Mark the order price condition as satisfied

        if (o.type == "Take Profit" && it->price >= o.trigger)  // Check the Take Profit order against its configured trigger price
            triggered = true;  // Mark the order price condition as satisfied

        if (!triggered)  // Check whether the price condition remains unsatisfied
            continue;  // Skip this record and move to the next loop iteration

        o.active = false;  // Deactivate the order before processing to prevent repeat execution
        if (o.type == "Limit Buy") {  // Check (o.type == "Limit Buy") before carrying out the following action

            double cost = it->price * o.quantity;  // Calculate the total cost of the automated purchase

            if (balance >= cost) {  // Execute the purchase only if cash is sufficient
                double totalCost =  // Declare the combined original and new purchase cost
                    it->averageCost * it->shares + cost;  // Add the automated purchase cost to the existing holding cost

                it->shares += o.quantity;  // Increase holdings by the automated order quantity
                it->averageCost = totalCost / it->shares;  // Recalculate weighted average cost after the purchase
                balance -= cost;  // Deduct purchase cost from available cash

                addHistory("Limit BUY " + o.symbol, true);  // Record this trade, rejection or order event in transaction history
            } else {  // Handle the alternative case when the preceding condition is false
                addHistory("Limit BUY rejected: insufficient balance", false);  // Record this trade, rejection or order event in transaction history
            }  // End the current scope
        } else {  // Handle the alternative case when the preceding condition is false

            if (it->shares >= o.quantity) {  // Execute the sale only if enough shares still remain
                double profit =  // Declare the profit or loss calculated from price and share quantity
                    (it->price - it->averageCost) * o.quantity;  // Calculate realized profit or loss for the automated sale

                it->shares -= o.quantity;  // Reduce holdings by the automated sale quantity
                balance += it->price * o.quantity;  // Add automated sale proceeds to cash
                realizedPL += profit;  // Accumulate the realized profit or loss

                if (it->shares == 0)  // Check whether all shares have been sold
                    it->averageCost = 0;  // Reset average cost after the last shares are sold

                setProperty("pendingTradeProfit", profit);  // Temporarily store this sale result for the history entry
                addHistory(o.type + " SELL " + o.symbol, true);  // Record this trade, rejection or order event in transaction history
            } else {  // Handle the alternative case when the preceding condition is false
                addHistory("Sell order rejected: insufficient shares", false);  // Record this trade, rejection or order event in transaction history
            }  // End the current scope
        }  // End the current scope

    }  // End the current scope

    refreshTables();  // Refresh displayed market, portfolio, order and chart information
    updateDashboard();  // Recalculate and display the account totals and performance statistics
    saveAccountData();  // Persist the current account state in SQLite
}  // End the current scope

// ================= BUY =================

void MainWindow::buyStock()  // Validates and executes a manual purchase
{  // Begin the function or scope body
    int index = stockCombo->currentIndex();  // Get the index of the stock selected in the drop-down

    if (index < 0 || index >= stocks.size())  // Validate the stock selection before accessing the vector
        return;  // Stop this function early because no further processing is needed

    Stock &s = stocks[index];  // Access the selected stock by reference so changes affect the original

    int quantity = static_cast<int>(quantitySpin->value());  // Convert the selected share quantity to an integer
    double cost = s.price * quantity;  // Multiply current price by requested shares to calculate purchase cost

    if (balance < cost) {  // Reject the purchase if available cash cannot cover its cost
        QMessageBox::warning(this, "Trading Error",  // Display a warning about an invalid operation to the user
                             "Insufficient balance!");  // Supply the text or message used by the preceding function call
        addHistory("BUY rejected: insufficient balance", false);  // Record this trade, rejection or order event in transaction history
        return;  // Stop this function early because no further processing is needed
    }  // End the current scope

    double totalCost =  // Declare the combined original and new purchase cost
        s.averageCost * s.shares + cost;  // Add the new purchase cost to the existing holding cost

    s.shares += quantity;  // Increase the number of owned shares
    s.averageCost = totalCost / s.shares;  // Calculate weighted average purchase cost per share
    balance -= cost;  // Deduct purchase cost from available cash

    addHistory("BUY " + s.symbol + " x " +  // Record this trade, rejection or order event in transaction history
                   QString::number(quantity), true);  // Format the numeric value as text, using the specified decimal precision

    refreshTables();  // Refresh displayed market, portfolio, order and chart information
    updateDashboard();  // Recalculate and display the account totals and performance statistics
}  // End the current scope

// ================= SELL =================

void MainWindow::sellStock()  // Validates and executes a manual sale
{  // Begin the function or scope body
    int index = stockCombo->currentIndex();  // Get the index of the stock selected in the drop-down

    if (index < 0 || index >= stocks.size())  // Validate the stock selection before accessing the vector
        return;  // Stop this function early because no further processing is needed

    Stock &s = stocks[index];  // Access the selected stock by reference so changes affect the original

    int quantity = static_cast<int>(quantitySpin->value());  // Convert the selected share quantity to an integer

    if (s.shares < quantity) {  // Reject sales larger than the owned quantity
        QMessageBox::warning(this, "Trading Error",  // Display a warning about an invalid operation to the user
                             "Not enough shares!");  // Supply the text or message used by the preceding function call
        addHistory("SELL rejected: insufficient shares", false);  // Record this trade, rejection or order event in transaction history
        return;  // Stop this function early because no further processing is needed
    }  // End the current scope

    double profit =  // Declare the profit or loss calculated from price and share quantity
        (s.price - s.averageCost) * quantity;  // Calculate realized profit or loss for the shares sold

    s.shares -= quantity;  // Reduce the number of shares owned
    balance += s.price * quantity;  // Add sale proceeds to the cash balance
    realizedPL += profit;  // Accumulate the realized profit or loss

    if (s.shares == 0)  // Check whether all shares have been sold
        s.averageCost = 0;  // Reset average cost when no shares remain

    setProperty("pendingTradeProfit", profit);  // Temporarily store this sale result for the history entry
    addHistory("SELL " + s.symbol + " x " +  // Record this trade, rejection or order event in transaction history
                   QString::number(quantity), true);  // Format the numeric value as text, using the specified decimal precision

    refreshTables();  // Refresh displayed market, portfolio, order and chart information
    updateDashboard();  // Recalculate and display the account totals and performance statistics
}  // End the current scope

// ================= PLACE ORDER =================

void MainWindow::placeOrder()  // Creates a conditional order
{  // Begin the function or scope body
    int index = stockCombo->currentIndex();  // Get the index of the stock selected in the drop-down

    if (index < 0 || index >= stocks.size())  // Validate the stock selection before accessing the vector
        return;  // Stop this function early because no further processing is needed

    Order o;  // Create a new order record
    o.symbol = stocks[index].symbol;  // Update the corresponding trading record field from the supplied value
    o.type = orderTypeCombo->currentText();  // Update the corresponding trading record field from the supplied value
    o.trigger = triggerSpin->value();  // Update the corresponding trading record field from the supplied value
    o.quantity = static_cast<int>(quantitySpin->value());  // Update the corresponding trading record field from the supplied value

    if (o.type != "Limit Buy" &&  // Check (o.type != "Limit Buy" && before carrying out the following action
        stocks[index].shares < o.quantity) {  // Require sufficient shares for sell-type orders
        QMessageBox::warning(  // Display a warning about an invalid operation to the user
            this, "Order Error",  // Supply the context or option for the preceding Qt function call
            "You must own enough shares for this sell order."  // Supply the text or message used by the preceding function call
            );  // End this block, initializer or function call
        return;  // Stop this function early because no further processing is needed
    }  // End the current scope

    orders.append(o);  // Append the new order to the dynamic array

    addHistory("New order: " + o.type + " " + o.symbol, true);  // Record this trade, rejection or order event in transaction history
    refreshTables();  // Refresh displayed market, portfolio, order and chart information
}  // End the current scope

// ================= CANCEL ORDER =================

void MainWindow::cancelOrder()  // Marks a selected pending order inactive
{  // Begin the function or scope body
    int row = orderTable->currentRow();  // Get or initialize the row index for the relevant table

    if (row < 0 || row >= orders.size()) {  // Validate the selected order table row
        QMessageBox::warning(this, "Order",  // Display a warning about an invalid operation to the user
                             "Select an order first.");  // Supply the text or message used by the preceding function call
        return;  // Stop this function early because no further processing is needed
    }  // End the current scope

    if (!orders[row].active) {  // Prevent cancelling an order that is already inactive
        QMessageBox::information(this, "Order",  // Display a confirmation or information message to the user
                                 "This order is already inactive.");  // Supply the text or message used by the preceding function call
        return;  // Stop this function early because no further processing is needed
    }  // End the current scope

    orders[row].active = false;  // Cancel the selected order without deleting its record

    addHistory("Order cancelled: " + orders[row].symbol, false);  // Record this trade, rejection or order event in transaction history
    refreshTables();  // Refresh displayed market, portfolio, order and chart information
}  // End the current scope

// ================= SAVE PORTFOLIO =================

void MainWindow::savePortfolio()  // Writes a manual text backup
{  // Begin the function or scope body
    const QString portfolioFileName = "portfolio_" + QString::fromLatin1(QCryptographicHash::hash(loggedInUsername.toUtf8(), QCryptographicHash::Sha256).toHex().left(12)) + ".txt";  // Build a user-specific backup filename from the first 12 hexadecimal SHA-256 characters of the username
    QFile file(portfolioFileName);  // Create a file object using the per-user backup filename

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {  // Try opening the backup file in the specified mode and handle failure
        QMessageBox::warning(this, "Save Error",  // Display a warning about an invalid operation to the user
                             "Could not save portfolio.");  // Supply the text or message used by the preceding function call
        return;  // Stop this function early because no further processing is needed
    }  // End the current scope

    QTextStream out(&file);  // Create a text stream to write the portfolio file

    out << balance << "\n";  // Write balance followed by a newline to the portfolio file
    out << realizedPL << "\n";  // Write realizedPL followed by a newline to the portfolio file
    out << stocks.size() << "\n";  // Write stocks.size() followed by a newline to the portfolio file

    for (const auto &s : stocks) {  // Traverse the stock records one at a time
        out << s.symbol << "\n";  // Write s.symbol followed by a newline to the portfolio file
        out << s.price << "\n";  // Write s.price followed by a newline to the portfolio file
        out << s.shares << "\n";  // Write s.shares followed by a newline to the portfolio file
        out << s.averageCost << "\n";  // Write s.averageCost followed by a newline to the portfolio file
    }  // End the current scope

    file.close();  // Close the file or window as appropriate

    if (QFile::exists(portfolioFileName + ".bak"))  // Check (QFile::exists(portfolioFileName + ".bak")) before carrying out the following action
        QFile::remove(portfolioFileName + ".bak");  // Remove the previous backup before creating the replacement

    QFile::copy(portfolioFileName, portfolioFileName + ".bak");  // Copy the saved portfolio file to its backup filename

    QMessageBox::information(this, "Saved",  // Display a confirmation or information message to the user
                             "Portfolio saved successfully!");  // Supply the text or message used by the preceding function call
}  // End the current scope

// ================= LOAD PORTFOLIO =================

void MainWindow::loadPortfolio()  // Validates and restores a manual text backup
{  // Begin the function or scope body
    const QString portfolioFileName = "portfolio_" + QString::fromLatin1(QCryptographicHash::hash(loggedInUsername.toUtf8(), QCryptographicHash::Sha256).toHex().left(12)) + ".txt";  // Build a user-specific backup filename from the first 12 hexadecimal SHA-256 characters of the username
    QFile file(portfolioFileName);  // Create a file object using the per-user backup filename

    if (!file.exists())  // Check (!file.exists()) before carrying out the following action
        file.setFileName(portfolioFileName + ".bak");  // Select an alternative file to open

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {  // Try opening the backup file in the specified mode and handle failure
        QMessageBox::warning(this, "Load Error",  // Display a warning about an invalid operation to the user
                             "Portfolio file not found.");  // Supply the text or message used by the preceding function call
        return;  // Stop this function early because no further processing is needed
    }  // End the current scope

    QTextStream in(&file);  // Create a text stream to read the portfolio file
    bool ok = false;  // Initialize the flag used to check numeric conversion success

    double newBalance = in.readLine().toDouble(&ok);  // Read the next backup line and convert it to a number while checking conversion success

    if (!ok || newBalance < 0) {  // Validate the parsed backup value before accepting it
        file.close();  // Close the file or window as appropriate
        QMessageBox::warning(this, "Load Error", "Invalid balance.");  // Display a warning about an invalid operation to the user
        return;  // Stop this function early because no further processing is needed
    }  // End the current scope

    double newRealized = in.readLine().toDouble(&ok);  // Read the next backup line and convert it to a number while checking conversion success

    if (!ok) {  // Validate the parsed backup value before accepting it
        file.close();  // Close the file or window as appropriate
        QMessageBox::warning(this, "Load Error", "Invalid P/L.");  // Display a warning about an invalid operation to the user
        return;  // Stop this function early because no further processing is needed
    }  // End the current scope

    int count = in.readLine().toInt(&ok);  // Read the next backup line and convert it to a number while checking conversion success

    if (!ok || count != stocks.size()) {  // Validate the parsed backup value before accepting it
        file.close();  // Close the file or window as appropriate
        QMessageBox::warning(this, "Load Error",  // Display a warning about an invalid operation to the user
                             "Incompatible portfolio.");  // Supply the text or message used by the preceding function call
        return;  // Stop this function early because no further processing is needed
    }  // End the current scope

    QVector<Stock> loadedStocks = stocks;  // Copy current stocks into a temporary vector so invalid backups do not partially overwrite them

    for (int i = 0; i < count; i++) {  // Repeat the following operation for each loop iteration

        QString symbol = in.readLine();  // Read the next backup line and store its text
        double price = in.readLine().toDouble(&ok);  // Read the next backup line and convert it to a number while checking conversion success

        if (!ok || price <= 0) {  // Validate the parsed backup value before accepting it
            file.close();  // Close the file or window as appropriate
            QMessageBox::warning(this, "Load Error",  // Display a warning about an invalid operation to the user
                                 "Invalid stock price.");  // Supply the text or message used by the preceding function call
            return;  // Stop this function early because no further processing is needed
        }  // End the current scope

        int shares = in.readLine().toInt(&ok);  // Read the next backup line and convert it to a number while checking conversion success

        if (!ok || shares < 0) {  // Validate the parsed backup value before accepting it
            file.close();  // Close the file or window as appropriate
            QMessageBox::warning(this, "Load Error",  // Display a warning about an invalid operation to the user
                                 "Invalid share quantity.");  // Supply the text or message used by the preceding function call
            return;  // Stop this function early because no further processing is needed
        }  // End the current scope

        double averageCost = in.readLine().toDouble(&ok);  // Read the next backup line and convert it to a number while checking conversion success

        if (!ok || averageCost < 0) {  // Validate the parsed backup value before accepting it
            file.close();  // Close the file or window as appropriate
            QMessageBox::warning(this, "Load Error",  // Display a warning about an invalid operation to the user
                                 "Invalid average cost.");  // Supply the text or message used by the preceding function call
            return;  // Stop this function early because no further processing is needed
        }  // End the current scope

        auto it = std::find_if(  // Start a linear search to locate the matching stock
            loadedStocks.begin(), loadedStocks.end(),  // Search all temporarily loaded stock records
            [&](const Stock &s) {  // Define a search predicate that captures local variables by reference
                return s.symbol == symbol;  // Match the stock symbol read from the backup
            }  // End the current scope
            );  // End this block, initializer or function call

        if (it == loadedStocks.end()) {  // Check whether the linear search failed to find a matching stock
            file.close();  // Close the file or window as appropriate
            QMessageBox::warning(this, "Load Error",  // Display a warning about an invalid operation to the user
                                 "Unknown stock.");  // Supply the text or message used by the preceding function call
            return;  // Stop this function early because no further processing is needed
        }  // End the current scope

        it->price = price;  // Update the corresponding trading record field from the supplied value
        it->previousPrice = price;  // Update the corresponding trading record field from the supplied value
        it->shares = shares;  // Update the corresponding trading record field from the supplied value
        it->averageCost = averageCost;  // Update the corresponding trading record field from the supplied value
        it->candles.clear();  // Remove existing records before restoring saved data
        it->candles.append({price, price, price, price});  // Append a record to the collection
    }  // End the current scope

    file.close();  // Close the file or window as appropriate

    balance = newBalance;  // Commit the validated cash balance from the backup
    realizedPL = newRealized;  // Commit the validated realized profit from the backup
    stocks = loadedStocks;  // Replace current stocks with the validated backup records
    saveAccountData();  // Persist the current account state in SQLite

    refreshTables();  // Refresh displayed market, portfolio, order and chart information
    updateDashboard();  // Recalculate and display the account totals and performance statistics

    QMessageBox::information(this, "Loaded",  // Display a confirmation or information message to the user
                             "Portfolio loaded successfully!");  // Supply the text or message used by the preceding function call
}  // End the current scope

// ================= CALCULATIONS =================

double MainWindow::marketValue() const  // Computes the current value of all holdings
{  // Begin the function or scope body
    double value = 0;  // Initialize the running total to zero

    for (const auto &s : stocks)  // Traverse the stock records one at a time
        value += s.price * s.shares;  // Add the current market value of this stock holding

    return value;  // Return value to the caller
}  // End the current scope

double MainWindow::unrealizedProfit() const  // Computes profit or loss on unsold shares
{  // Begin the function or scope body
    double value = 0;  // Initialize the running total to zero

    for (const auto &s : stocks)  // Traverse the stock records one at a time
        value += (s.price - s.averageCost) * s.shares;  // Add the unrealized profit or loss of this holding

    return value;  // Return value to the caller
}  // End the current scope

// ================= DASHBOARD =================

void MainWindow::updateDashboard()  // Updates account totals and personal performance statistics
{  // Begin the function or scope body
    double unrealized = unrealizedProfit();  // Calculate total profit or loss on unsold shares
    double total = realizedPL + unrealized;  // Combine realized and unrealized profit or loss
    double portfolio = marketValue();  // Calculate the market value of all owned shares
    double equity = balance + portfolio;  // Add cash and holdings to calculate account equity

    double totalReturn =  // Declare the percentage return on initial capital
        total / 100000.0 * 100.0;  // Calculate percentage return relative to starting capital

    balanceLabel->setText(  // Update the displayed label text
        "$ " + QString::number(balance, 'f', 2)  // Supply the text or message used by the preceding function call
        );  // End this block, initializer or function call

    realizedLabel->setText(  // Update the displayed label text
        "$ " + QString::number(realizedPL, 'f', 2)  // Supply the text or message used by the preceding function call
        );  // End this block, initializer or function call

    unrealizedLabel->setText(  // Update the displayed label text
        "$ " + QString::number(unrealized, 'f', 2)  // Supply the text or message used by the preceding function call
        );  // End this block, initializer or function call

    totalPLLabel->setText(  // Update the displayed label text
        "$ " + QString::number(total, 'f', 2)  // Supply the text or message used by the preceding function call
        );  // End this block, initializer or function call

    portfolioValueLabel->setText(  // Update the displayed label text
        "$ " + QString::number(portfolio, 'f', 2)  // Supply the text or message used by the preceding function call
        );  // End this block, initializer or function call

    equityLabel->setText(  // Update the displayed label text
        "$ " + QString::number(equity, 'f', 2)  // Supply the text or message used by the preceding function call
        );  // End this block, initializer or function call

    returnLabel->setText(  // Update the displayed label text
        QString::number(totalReturn, 'f', 2) + "%"  // Format the numeric value as text, using the specified decimal precision
        );  // End this block, initializer or function call

    // PROFIT GREEN / LOSS RED
    QString profitStyle =  // Declare the variable whose value is calculated on the next line
        "color:#20C878;font-weight:bold;font-size:15px;";  // Supply the text or message used by the preceding function call

    QString lossStyle =  // Declare the variable whose value is calculated on the next line
        "color:#FF5555;font-weight:bold;font-size:15px;";  // Supply the text or message used by the preceding function call

    realizedLabel->setStyleSheet(  // Apply Qt stylesheet rules to control appearance
        realizedPL >= 0 ? profitStyle : lossStyle  // Choose the profit or loss stylesheet based on whether the value is nonnegative
        );  // End this block, initializer or function call

    unrealizedLabel->setStyleSheet(  // Apply Qt stylesheet rules to control appearance
        unrealized >= 0 ? profitStyle : lossStyle  // Choose the profit or loss stylesheet based on whether the value is nonnegative
        );  // End this block, initializer or function call

    totalPLLabel->setStyleSheet(  // Apply Qt stylesheet rules to control appearance
        total >= 0 ? profitStyle : lossStyle  // Choose the profit or loss stylesheet based on whether the value is nonnegative
        );  // End this block, initializer or function call

    returnLabel->setStyleSheet(  // Apply Qt stylesheet rules to control appearance
        totalReturn >= 0 ? profitStyle : lossStyle  // Choose the profit or loss stylesheet based on whether the value is nonnegative
        );  // End this block, initializer or function call

    // Calculate statistics from this account's executed transactions.
    int buys = 0, sells = 0, wins = 0, losses = 0, even = 0, unknown = 0;  // Initialize purchase, sale, win, loss, break-even and unknown counters
    double best = 0.0, worst = 0.0;  // Initialize the largest profit and largest loss accumulators
    static const QRegularExpression buyPattern("^(BUY [A-Z]+ x [0-9]+|Limit BUY [A-Z]+)$");  // Compile a reusable pattern to recognize completed buy transaction messages
    static const QRegularExpression sellPattern("^(SELL [A-Z]+ x [0-9]+|(Limit Sell|Stop Loss|Take Profit) SELL [A-Z]+)$");  // Compile a reusable pattern to recognize completed sell transaction messages
    for (int row = 0; row < historyTable->rowCount(); ++row) {  // Traverse transaction history rows to process recorded information
        const auto *item = historyTable->item(row, 1);  // Retrieve the transaction message cell for this history row
        if (!item) continue;  // Skip a missing transaction cell to avoid dereferencing a null pointer
        const QString message = item->text();  // Read the transaction message for performance classification
        if (buyPattern.match(message).hasMatch()) ++buys;  // Count successful manual or automated purchase messages
        if (!sellPattern.match(message).hasMatch()) continue;  // Skip history entries that are not completed sales
        ++sells;  // Count an executed sale
        const QVariant result = item->data(Qt::UserRole);  // Retrieve the saved individual sale profit from the table cell
        if (!result.isValid()) { ++unknown; continue; }  // Count older sales without profit metadata separately
        double profit = result.toDouble();  // Convert the recorded sale result to a numeric value
        if (profit > 0.0) { ++wins; best = qMax(best, profit); }  // Count a profitable sale and update the largest recorded profit
        else if (profit < 0.0) { ++losses; worst = qMin(worst, profit); }  // Count a losing sale and update the largest recorded loss
        else ++even;  // Count a zero-profit sale as break-even
    }  // End the current scope
    const int recorded = wins + losses + even;  // Count sales with known profit results for the win-rate denominator
    auto put = [this](int row, const QString &label, const QString &value,  // Define a helper lambda for filling performance report rows
                      const QString &color = QString("#e8eef5")) {  // Accept an optional text color for the report value
        leaderboardTable->setItem(row, 0, new QTableWidgetItem(label));  // Create QTableWidgetItem — represents an individual table cell
        auto *item = new QTableWidgetItem(value);  // Create QTableWidgetItem — represents an individual table cell
        item->setForeground(QColor(color));  // Set the text color of the table cell
        leaderboardTable->setItem(row, 1, item);  // Place a table cell at the specified row and column
    };  // End this block, initializer or function call
    put(0, "Total executed trades", QString::number(buys + sells));  // Display the Total executed trades metric in the personal performance report
    put(1, "Completed sell trades", QString::number(sells));  // Display the Completed sell trades metric in the personal performance report
    put(2, "Profitable sells", QString::number(wins), GREEN);  // Display the Profitable sells metric in the personal performance report
    put(3, "Losing sells", QString::number(losses), RED);  // Display the Losing sells metric in the personal performance report
    put(4, "Break-even sells", QString::number(even));  // Display the Break-even sells metric in the personal performance report
    put(5, "Win rate (recorded sells)", recorded ? QString::number(100.0 * wins / recorded, 'f', 2) + "%" : QString("N/A"));  // Display the Win rate (recorded sells) metric in the personal performance report
    put(6, "Highest profit", wins ? "$ " + QString::number(best, 'f', 2) : QString("N/A"), GREEN);  // Display the Highest profit metric in the personal performance report
    put(7, "Highest loss", losses ? "$ " + QString::number(worst, 'f', 2) : QString("N/A"), RED);  // Display the Highest loss metric in the personal performance report
    put(8, "Older sells without profit data", QString::number(unknown));  // Display the Older sells without profit data metric in the personal performance report
}  // End the current scope

// ================= REFRESH TABLES =================

void MainWindow::refreshTables()  // Refreshes the market, portfolio, order tables and chart
{  // Begin the function or scope body
    // MARKET TABLE
    marketTable->setRowCount(stocks.size());  // Set the number of table rows

    for (int i = 0; i < stocks.size(); i++) {  // Traverse the stock records one at a time

        const Stock &s = stocks[i];  // Read the stock at this index by reference without copying it

        marketTable->setItem(  // Place a table cell at the specified row and column
            i, 0, new QTableWidgetItem(s.symbol)  // Create QTableWidgetItem — represents an individual table cell
            );  // End this block, initializer or function call

        marketTable->setItem(  // Place a table cell at the specified row and column
            i, 1, new QTableWidgetItem(s.name)  // Create QTableWidgetItem — represents an individual table cell
            );  // End this block, initializer or function call

        QTableWidgetItem *priceItem =  // Retrieve or prepare a table item for the current record
            new QTableWidgetItem(  // Create QTableWidgetItem — represents an individual table cell
                "$ " + QString::number(s.price, 'f', 2)  // Supply the text or message used by the preceding function call
                );  // End this block, initializer or function call

        priceItem->setForeground(  // Set the text color of the table cell
            QColor(s.price >= s.previousPrice ? GREEN : RED)  // Select green or red according to the current comparison
            );  // End this block, initializer or function call

        marketTable->setItem(i, 2, priceItem);  // Place a table cell at the specified row and column
    }  // End the current scope

    // PORTFOLIO TABLE
    int rows = 0;  // Initialize the number of portfolio rows to zero

    for (const auto &s : stocks) {  // Traverse the stock records one at a time
        if (s.shares > 0)  // Count only stocks with positive owned quantities
            rows++;  // Advance the rows counter by one
    }  // End the current scope

    portfolioTable->setRowCount(rows);  // Set the number of table rows

    int row = 0;  // Get or initialize the row index for the relevant table

    for (const auto &s : stocks) {  // Traverse the stock records one at a time

        if (s.shares <= 0)  // Skip stocks with no shares in the portfolio
            continue;  // Skip this record and move to the next loop iteration

        double profit =  // Declare the profit or loss calculated from price and share quantity
            (s.price - s.averageCost) * s.shares;  // Calculate unrealized profit or loss for all shares of this stock

        portfolioTable->setItem(  // Place a table cell at the specified row and column
            row, 0, new QTableWidgetItem(s.symbol)  // Create QTableWidgetItem — represents an individual table cell
            );  // End this block, initializer or function call

        portfolioTable->setItem(  // Place a table cell at the specified row and column
            row, 1,  // Specify the table row and column for this cell
            new QTableWidgetItem(QString::number(s.shares))  // Create QTableWidgetItem — represents an individual table cell
            );  // End this block, initializer or function call

        portfolioTable->setItem(  // Place a table cell at the specified row and column
            row, 2,  // Specify the table row and column for this cell
            new QTableWidgetItem(  // Create QTableWidgetItem — represents an individual table cell
                QString::number(s.averageCost, 'f', 2)  // Format the numeric value as text, using the specified decimal precision
                )  // End this block, initializer or function call
            );  // End this block, initializer or function call

        portfolioTable->setItem(  // Place a table cell at the specified row and column
            row, 3,  // Specify the table row and column for this cell
            new QTableWidgetItem(  // Create QTableWidgetItem — represents an individual table cell
                QString::number(s.price, 'f', 2)  // Format the numeric value as text, using the specified decimal precision
                )  // End this block, initializer or function call
            );  // End this block, initializer or function call

        QTableWidgetItem *profitItem =  // Retrieve or prepare a table item for the current record
            new QTableWidgetItem(  // Create QTableWidgetItem — represents an individual table cell
                QString::number(profit, 'f', 2)  // Format the numeric value as text, using the specified decimal precision
                );  // End this block, initializer or function call

        profitItem->setForeground(  // Set the text color of the table cell
            QColor(profit >= 0 ? GREEN : RED)  // Select green or red according to the current comparison
            );  // End this block, initializer or function call

        portfolioTable->setItem(row, 4, profitItem);  // Place a table cell at the specified row and column

        row++;  // Advance the row counter by one
    }  // End the current scope

    // ORDER TABLE
    orderTable->setRowCount(orders.size());  // Set the number of table rows

    for (int i = 0; i < orders.size(); i++) {  // Traverse the order records one at a time

        const Order &o = orders[i];  // Read the order at this index by reference without copying it

        orderTable->setItem(  // Place a table cell at the specified row and column
            i, 0, new QTableWidgetItem(o.symbol)  // Create QTableWidgetItem — represents an individual table cell
            );  // End this block, initializer or function call

        orderTable->setItem(  // Place a table cell at the specified row and column
            i, 1, new QTableWidgetItem(o.type)  // Create QTableWidgetItem — represents an individual table cell
            );  // End this block, initializer or function call

        orderTable->setItem(  // Place a table cell at the specified row and column
            i, 2,  // Specify the table row and column for this cell
            new QTableWidgetItem(  // Create QTableWidgetItem — represents an individual table cell
                QString::number(o.trigger, 'f', 2)  // Format the numeric value as text, using the specified decimal precision
                )  // End this block, initializer or function call
            );  // End this block, initializer or function call

        orderTable->setItem(  // Place a table cell at the specified row and column
            i, 3,  // Specify the table row and column for this cell
            new QTableWidgetItem(QString::number(o.quantity))  // Create QTableWidgetItem — represents an individual table cell
            );  // End this block, initializer or function call

        QTableWidgetItem *statusItem =  // Retrieve or prepare a table item for the current record
            new QTableWidgetItem(  // Create QTableWidgetItem — represents an individual table cell
                o.active ? "PENDING" : "INACTIVE"  // Display whether this order is pending or inactive
                );  // End this block, initializer or function call

        statusItem->setForeground(  // Set the text color of the table cell
            QColor(o.active ? GREEN : RED)  // Select green or red according to the current comparison
            );  // End this block, initializer or function call

        orderTable->setItem(i, 4, statusItem);  // Place a table cell at the specified row and column
    }  // End the current scope

    // SELECTED COMPANY CHART
    int selected = stockCombo->currentIndex();  // Get the selected company index for the chart

    if (selected >= 0 && selected < stocks.size()) {  // Ensure the selected stock index is valid before updating the chart

        chart->setStockName(  // Update the chart title to identify the selected company
            stocks[selected].symbol + " - " +  // Supply the selected stock data to the preceding operation
            stocks[selected].name  // Supply the selected stock data to the preceding operation
            );  // End this block, initializer or function call

        chart->setCurrentPrice(stocks[selected].price);  // Display the selected stock current simulated price
        chart->setCandles(stocks[selected].candles);  // Pass the selected stock candle history to the chart
    }  // End the current scope
}  // End the current scope

// ================= TRANSACTION HISTORY =================

void MainWindow::addHistory(const QString &message, bool success)  // Records a transaction and saves account state
{  // Begin the function or scope body
    int row = historyTable->rowCount();  // Get or initialize the row index for the relevant table

    historyTable->insertRow(row);  // Insert a new row into the table

    QTableWidgetItem *timeItem =  // Retrieve or prepare a table item for the current record
        new QTableWidgetItem(  // Create QTableWidgetItem — represents an individual table cell
            QDateTime::currentDateTime().toString("hh:mm:ss")  // Format the current local time as hours, minutes and seconds
            );  // End this block, initializer or function call

    QTableWidgetItem *messageItem =  // Retrieve or prepare a table item for the current record
        new QTableWidgetItem(message);  // Create QTableWidgetItem — represents an individual table cell

    const QVariant tradeProfit = property("pendingTradeProfit");  // Read the temporary sale profit associated with this history entry
    if (tradeProfit.isValid()) {  // Check (tradeProfit.isValid()) before carrying out the following action
        messageItem->setData(Qt::UserRole, tradeProfit);  // Attach the numeric profit to the transaction cell for later statistics
        setProperty("pendingTradeProfit", QVariant());  // Clear the temporary result so it is not reused by another transaction
    }  // End the current scope

    QColor color(success ? GREEN : RED);  // Prepare the color used to display the current result or candle

    timeItem->setForeground(color);  // Set the text color of the table cell
    messageItem->setForeground(color);  // Set the text color of the table cell

    historyTable->setItem(row, 0, timeItem);  // Place a table cell at the specified row and column
    historyTable->setItem(row, 1, messageItem);  // Place a table cell at the specified row and column

    historyTable->scrollToBottom();  // Scroll to the newest transaction
    saveAccountData();  // Persist the current account state in SQLite
}  // End the current scope


// SQLite persistence: compatible with the existing multi-user database.
QJsonObject MainWindow::accountDataToJson() const  // Serializes the current account into JSON
{  // Begin the function or scope body
    QJsonObject root;  // Create or extract a JSON object containing named fields
    root["balance"] = balance;  // Store balance in the JSON object for persistence
    root["realizedPL"] = realizedPL;  // Store realizedPL in the JSON object for persistence
    QJsonArray stockArray;  // Create a JSON array to collect records before saving
    for (const Stock &s : stocks) {  // Traverse the stock records one at a time
        QJsonObject item;  // Create or extract a JSON object containing named fields
        item["symbol"] = s.symbol;  // Store symbol in the JSON object for persistence
        item["price"] = s.price;  // Store price in the JSON object for persistence
        item["shares"] = s.shares;  // Store shares in the JSON object for persistence
        item["averageCost"] = s.averageCost;  // Store averageCost in the JSON object for persistence
        item["previousPrice"] = s.previousPrice;  // Store previousPrice in the JSON object for persistence
        QJsonArray ca;  // Create a JSON array to collect records before saving
        for (const Candle &c : s.candles) {  // Traverse the candle history for drawing or serialization
            QJsonObject v;  // Create or extract a JSON object containing named fields
            v["open"] = c.open; v["high"] = c.high;  // Store open and high in the JSON object for persistence
            v["low"] = c.low; v["close"] = c.close;  // Store low and close in the JSON object for persistence
            ca.append(v);  // Append a record to the collection
        }  // End the current scope
        item["candles"] = ca;  // Store candles in the JSON object for persistence
        stockArray.append(item);  // Append a record to the collection
    }  // End the current scope
    root["stocks"] = stockArray;  // Store stocks in the JSON object for persistence
    QJsonArray oa;  // Create a JSON array to collect records before saving
    for (const Order &o : orders) {  // Traverse the order records one at a time
        QJsonObject v;  // Create or extract a JSON object containing named fields
        v["symbol"] = o.symbol; v["type"] = o.type;  // Store symbol and type in the JSON object for persistence
        v["trigger"] = o.trigger; v["quantity"] = o.quantity;  // Store trigger and quantity in the JSON object for persistence
        v["active"] = o.active;  // Store active in the JSON object for persistence
        oa.append(v);  // Append a record to the collection
    }  // End the current scope
    root["orders"] = oa;  // Store orders in the JSON object for persistence
    QJsonArray ha;  // Create a JSON array to collect records before saving
    for (int row = 0; row < historyTable->rowCount(); ++row) {  // Traverse transaction history rows to process recorded information
        QJsonObject v;  // Create or extract a JSON object containing named fields
        auto *t = historyTable->item(row, 0);  // Retrieve or prepare a table item for the current record
        auto *m = historyTable->item(row, 1);  // Retrieve or prepare a table item for the current record
        v["time"] = t ? t->text() : QString();  // Store time in the JSON object for persistence
        v["message"] = m ? m->text() : QString();  // Store message in the JSON object for persistence
        if (m) {  // Check that the message cell exists before reading its metadata
            v["color"] = m->foreground().color().name();  // Store color in the JSON object for persistence
            if (m->data(Qt::UserRole).isValid())  // Check whether this transaction has individual trade profit metadata
                v["tradeProfit"] = m->data(Qt::UserRole).toDouble();  // Store tradeProfit in the JSON object for persistence
        }  // End the current scope
        ha.append(v);  // Append a record to the collection
    }  // End the current scope
    root["history"] = ha;  // Store history in the JSON object for persistence
    return root;  // Return the complete account JSON object
}  // End the current scope

void MainWindow::accountDataFromJson(const QJsonObject &root)  // Restores account state from JSON
{  // Begin the function or scope body
    balance = root.value("balance").toDouble(100000.0);  // Restore saved cash or use $100,000 if the balance field is missing
    realizedPL = root.value("realizedPL").toDouble();  // Restore accumulated realized profit or loss from JSON
    for (const QJsonValue &value : root.value("stocks").toArray()) {  // Traverse the stock records one at a time
        QJsonObject v = value.toObject();  // Create or extract a JSON object containing named fields
        for (Stock &s : stocks) {  // Traverse the stock records one at a time
            if (s.symbol != v.value("symbol").toString()) continue;  // Skip stocks whose symbol does not match the saved record
            s.price = v.value("price").toDouble(s.price);  // Read price from saved JSON and restore the corresponding value
            s.shares = v.value("shares").toInt();  // Read shares from saved JSON and restore the corresponding value
            s.averageCost = v.value("averageCost").toDouble();  // Read averageCost from saved JSON and restore the corresponding value
            s.previousPrice = v.value("previousPrice").toDouble(s.price);  // Read previousPrice from saved JSON and restore the corresponding value
            s.candles.clear();  // Remove existing records before restoring saved data
            for (const QJsonValue &cv : v.value("candles").toArray()) {  // Traverse the candle history for drawing or serialization
                QJsonObject c = cv.toObject();  // Create or extract a JSON object containing named fields
                s.candles.append({c.value("open").toDouble(), c.value("high").toDouble(), c.value("low").toDouble(), c.value("close").toDouble()});  // Read open, high, low, close from saved JSON and restore the corresponding value
            }  // End the current scope
            if (s.candles.isEmpty()) s.candles.append({s.price,s.price,s.price,s.price});  // Create an initial flat candle if the restored history is empty
            break;  // Exit the current loop because the matching stock has been found
        }  // End the current scope
    }  // End the current scope
    orders.clear();  // Remove existing records before restoring saved data
    for (const QJsonValue &value : root.value("orders").toArray()) {  // Traverse the order records one at a time
        QJsonObject v = value.toObject();  // Create or extract a JSON object containing named fields
        Order o;  // Create a new order record
        o.symbol = v.value("symbol").toString(); o.type = v.value("type").toString();  // Read symbol, type from saved JSON and restore the corresponding value
        o.trigger = v.value("trigger").toDouble(); o.quantity = v.value("quantity").toInt();  // Read trigger, quantity from saved JSON and restore the corresponding value
        o.active = v.value("active").toBool(true);  // Read active from saved JSON and restore the corresponding value
        orders.append(o);  // Append the new order to the dynamic array
    }  // End the current scope
    historyTable->setRowCount(0);  // Set the number of table rows
    for (const QJsonValue &value : root.value("history").toArray()) {  // Traverse the saved JSON array to restore its records
        QJsonObject v = value.toObject();  // Create or extract a JSON object containing named fields
        int row = historyTable->rowCount();  // Get or initialize the row index for the relevant table
        historyTable->insertRow(row);  // Insert a new row into the table
        auto *t = new QTableWidgetItem(v.value("time").toString());  // Read time from saved JSON and restore the corresponding value
        auto *m = new QTableWidgetItem(v.value("message").toString());  // Read message from saved JSON and restore the corresponding value
        if (v.value("tradeProfit").isDouble())  // Restore individual sale profit metadata only when a numeric value was saved
            m->setData(Qt::UserRole, v.value("tradeProfit").toDouble());  // Read tradeProfit from saved JSON and restore the corresponding value
        QColor color(v.value("color").toString("#e8eef5"));  // Prepare the color used to display the current result or candle
        t->setForeground(color); m->setForeground(color);  // Set the text color of the table cell
        historyTable->setItem(row,0,t); historyTable->setItem(row,1,m);  // Place a table cell at the specified row and column
    }  // End the current scope
}  // End the current scope

void MainWindow::saveAccountData()  // Persists the logged-in account to SQLite
{  // Begin the function or scope body
    QSqlQuery query;  // Create a query using the default SQL database connection
    query.prepare("INSERT INTO account_data(username, data) VALUES(:username, :data) ON CONFLICT(username) DO UPDATE SET data = excluded.data");  // Prepare a parameterized SQL upsert to insert or update the account JSON
    query.bindValue(":username", loggedInUsername);  // Bind the current username to select or update only this account
    query.bindValue(":data", QString::fromUtf8(QJsonDocument(accountDataToJson()).toJson(QJsonDocument::Compact)));  // Bind the serialized account JSON to the SQL data parameter
    if (!query.exec()) qWarning() << "Could not save account:" << query.lastError().text();  // Execute the prepared query and handle any database error
}  // End the current scope

void MainWindow::loadAccountData()  // Loads saved data for the logged-in account
{  // Begin the function or scope body
    QSqlQuery query;  // Create a query using the default SQL database connection
    query.prepare("SELECT data FROM account_data WHERE username = :username");  // Prepare a parameterized SQL SELECT to retrieve the current account JSON
    query.bindValue(":username", loggedInUsername);  // Bind the current username to select or update only this account
    if (!query.exec()) { qWarning() << query.lastError().text(); return; }  // Execute the prepared query and handle any database error
    if (query.next()) {  // Check whether a saved account record was found
        QJsonDocument doc = QJsonDocument::fromJson(query.value(0).toByteArray());  // Parse the stored database bytes into a JSON document
        if (doc.isObject()) accountDataFromJson(doc.object());  // Restore the account only if the parsed JSON is an object
    }  // End the current scope
}  // End the current scope