#include <iostream>
#include <cassert>
#include <cstring>
#include "../src/output.h"

using namespace std;

const string RESET  = "\033[0m";
const string GREEN  = "\033[32m";
const string RED    = "\033[31m";
const string YELLOW = "\033[33m";
const string CYAN   = "\033[36m";
const string BOLD   = "\033[1m";

void garis() {
    cout << CYAN
         << "+----------------------------------------------+\n"
         << RESET;
}

int main() {
    cout << CYAN << BOLD;
    garis();
    cout << "          MARITIME RF MONITOR\n";
    cout << "             STATUS OUTPUT\n";
    garis();
    cout << RESET;

    const char* pesanNormal = pesanStatus(NORMAL);
    cout << "\n" << GREEN << BOLD
         << "[01] NORMAL\n"
         << RESET;
    cout << "     " << pesanNormal << "\n";
    assert(strcmp(pesanNormal, "Status: Aman") == 0);

    const char* pesanConstant = pesanStatus(CONSTANT_JAMMING);
    cout << "\n" << RED << BOLD
         << "[02] CONSTANT JAMMING\n"
         << RESET;
    cout << "     " << pesanConstant << "\n";
    assert(strcmp(pesanConstant, "PERINGATAN: Constant Jamming") == 0);

    const char* pesanPeriodic = pesanStatus(PERIODIC_JAMMING);
    cout << "\n" << YELLOW << BOLD
         << "[03] PERIODIC JAMMING\n"
         << RESET;
    cout << "     " << pesanPeriodic << "\n";
    assert(strcmp(pesanPeriodic, "PERINGATAN: Periodic Jamming") == 0);

    const char* pesanUnknown = pesanStatus(STATUS_TIDAK_DIKENAL);
    cout << "\n" << CYAN << BOLD
         << "[04] UNKNOWN STATUS\n"
         << RESET;
    cout << "     " << pesanUnknown << "\n";
    assert(strcmp(pesanUnknown, "Status tidak dikenal") == 0);

    cout << "\n";
    garis();
    cout << GREEN << BOLD
         << "          OUTPUT TEST SELESAI\n"
         << RESET;
    garis();

    return 0;
}