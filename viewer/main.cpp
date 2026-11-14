/*
 * RetroShare Remote Desktop plugin
 * Copyright (C) 2026 RemoteDesktop contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published
 * by the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include "ViewerWindow.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QLabel>
#include <QSettings>
#include <QMessageBox>
#include <QPushButton>
#include <QInputDialog>
#include <iostream>
#include <string>

namespace {
// Accepts "host", "host:display" (5900+display) or "host::port", like other VNC viewers.
bool parseAddress(const QString& text, QString* host, quint16* port) {
    QString t = text.trimmed();
    if(t.isEmpty()) return false;
    int value = 5900;
    const int dbl = t.indexOf("::");
    if(dbl >= 0) {
        bool ok = false; value = t.mid(dbl + 2).toInt(&ok); if(!ok) return false;
        t = t.left(dbl);
    } else if(t.count(':') == 1) {
        bool ok = false; const int display = t.mid(t.indexOf(':') + 1).toInt(&ok); if(!ok) return false;
        value = display < 100 ? 5900 + display : display;
        t = t.left(t.indexOf(':'));
    }
    if(t.startsWith('[') && t.endsWith(']')) t = t.mid(1, t.size() - 2);
    if(t.isEmpty() || value <= 0 || value > 65535) return false;
    *host = t; *port = quint16(value);
    return true;
}
bool askConnection(ViewerOptions& o) {
    QDialog dialog;
    dialog.setWindowTitle("RetroShare VNC Viewer — Connect");
    auto* form = new QFormLayout(&dialog);
    auto* note = new QLabel("To view a RetroShare friend, use \"Request desktop\" in RetroShare's Remote Desktop page; "
                            "the viewer then opens automatically over the encrypted RetroShare link.\n"
                            "Here you can connect directly to any VNC server (not encrypted by this viewer).");
    note->setWordWrap(true);
    form->addRow(note);
    QSettings settings("RetroShare", "RetroShareVNCViewer");
    auto* address = new QLineEdit(settings.value("lastAddress", "127.0.0.1::5900").toString());
    auto* password = new QLineEdit; password->setEchoMode(QLineEdit::Password);
    form->addRow("VNC server:", address);
    form->addRow("Password:", password);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText("Connect");
    form->addRow(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    while(dialog.exec() == QDialog::Accepted) {
        if(parseAddress(address->text(), &o.host, &o.port)) {
            settings.setValue("lastAddress", address->text().trimmed());
            o.password = password->text().toUtf8();
            password->clear();
            return true;
        }
        QMessageBox::warning(&dialog, "RetroShare VNC Viewer", "Enter an address like host, host:1 or host::5901.");
    }
    return false;
}
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("RetroShare VNC Viewer");
    QApplication::setOrganizationName("RetroShare");
    QApplication::setApplicationVersion("0.2.0");
    qRegisterMetaType<uint32_t>("uint32_t");

    QCommandLineParser parser;
    parser.setApplicationDescription("VNC viewer for RetroShare Remote Desktop sessions");
    parser.addHelpOption(); parser.addVersionOption();
    QCommandLineOption host("host", "VNC server host.", "host");
    QCommandLineOption port("port", "VNC server TCP port.", "port");
    QCommandLineOption passwordStdin("password-stdin", "Read the password from the first line of standard input.");
    QCommandLineOption managed("managed", "Started by the RetroShare plugin: close with the session, offer RetroShare file sending.");
    QCommandLineOption title("title", "Window title (friend name).", "title");
    parser.addOptions({host, port, passwordStdin, managed, title});
    parser.addPositionalArgument("address", "Optional server address: host, host:display or host::port.");
    parser.process(app);

    ViewerOptions options;
    options.managed = parser.isSet(managed);
    options.title = parser.value(title);
    if(parser.isSet(passwordStdin)) {
        std::string line;
        std::getline(std::cin, line);
        if(!line.empty() && line.back() == '\r') line.pop_back();
        options.password = QByteArray::fromStdString(line);
        std::fill(line.begin(), line.end(), '\0');
    }
    bool haveAddress = false;
    if(parser.isSet(host) || parser.isSet(port)) {
        bool ok = true;
        options.host = parser.value(host).isEmpty() ? "127.0.0.1" : parser.value(host);
        const int p = parser.value(port).isEmpty() ? 5900 : parser.value(port).toInt(&ok);
        if(!ok || p <= 0 || p > 65535) { std::cerr << "Invalid --port\n"; return 2; }
        options.port = quint16(p); haveAddress = true;
    } else if(!parser.positionalArguments().isEmpty()) {
        haveAddress = parseAddress(parser.positionalArguments().first(), &options.host, &options.port);
        if(!haveAddress) { std::cerr << "Invalid address\n"; return 2; }
        if(!parser.isSet(passwordStdin)) {
            bool ok = false;
            const QString pw = QInputDialog::getText(nullptr, "RetroShare VNC Viewer", "Password (leave empty if none):",
                                                     QLineEdit::Password, {}, &ok);
            if(!ok) return 0;
            options.password = pw.toUtf8();
        }
    }
    if(!haveAddress && !askConnection(options)) return 0;

    ViewerWindow window(options);
    options.password.fill('\0');
    window.show();
    return app.exec();
}
