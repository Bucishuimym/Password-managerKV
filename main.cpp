#include <cstring>
#include <cstdlib>
#include <windows.h>
#include <QApplication>
#include <QLocale>
#include <QTranslator>
#include "OverAllkv.h"
#include "Login.h"

using namespace std;

int main(int argc, char *argv[]){

    QApplication a(argc, argv);

    QTranslator translator;
    const QStringList uiLanguages = QLocale::system().uiLanguages();
    for (const QString &locale : uiLanguages) {
        const QString baseName = "passwordmanager_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            a.installTranslator(&translator);
            break;
        }
    }
    Login w;
    w.show();

    inFile();
    if (userCount == 0)
        initAdmin();

    /*int choice;
    while (true)
    {
        system("cls");
        cout << "=================================================================" << endl;
        cout << "                   +----- Main Menu -----+" << endl;
        cout << "                   |  1. Login           |" << endl;
        cout << "                   |  2. Sign Up         |" << endl;
        cout << "                   |  3. Logout          |" << endl;
        cout << "                   +---------------------+" << endl;
        cout << endl;
        cout << "Enter your choice please: ";
        cin >> choice;
        if (!cin) {
            bool atEof = cin.eof();
            cin.clear();
            cin.ignore(1000, '\n');
            if (atEof) {
                outFile();
                return 0;
            }
            cout << "Invalid input, please enter a number!" << endl;
            system("pause");
            continue;
        }

        switch (choice) {
        case 1:
        {
            int loginToken;
            while (true)
            {
                loginToken = login(ruletoken);
                if (loginToken == 1)
                {
                    if (ruletoken == RULE_ADMIN) {
                        adminMenu();
                        outFile();      
                    }
                    else if (ruletoken == RULE_USER) {
                        userMenu();
                        outFile();
                    }
                    else
                        throw "[INFO] - error: Unknown rule token";
                    break;
                }
                else if (loginToken == -1)
                    break;
            }
            break;
        }
        case 2:
            signUp();
            break;
        case 3:
            outFile();
            cout << "Thank you again!" << endl;
            system("pause");
            return 0;
            break;
        default:
        {
            cout << "Invalid choice, please try again!" << endl;
            system("pause");
            break;
        }
        }
    }

*/
    return QApplication::exec();
}