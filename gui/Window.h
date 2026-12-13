#pragma once
#include "cinema/DataStore.h"
#include <QMainWindow>

class QVBoxLayout;

class Window : public QMainWindow {
public:
    Window();

private:
    cinema::Cinema cinema{"Звезда"};
    cinema::DataStore store{"data"};
    QVBoxLayout* page(const QString& title, int tab);
    void board();
    void hall(int id);
    void tickets();
    void addShow();
    void book(int id, const std::vector<cinema::SeatPosition>& seats, double total);
    bool save();
};
