// agentaskpass — sudo -A askpass helper, modelled on KDE's ksshaskpass.
//
// One-shot process per invocation, no daemon, no socket, no polling:
//   1. Read the cached sudo password from QtKeychain (KWallet).
//   2. Always show a dialog, pre-filled (masked) with the cached value:
//      Enter confirms, editing replaces, Cancel fails closed.
//   3. On accept, store it again if "Remember password" is checked
//      (or delete it if unchecked), then print it to stdout.
//
// The wallet is encrypted at rest, unlocked at login and locked on
// logout by kwalletd — session lifetime is the wallet's job, not ours.

#include <sys/resource.h>
#include <unistd.h>

#include <QApplication>
#include <QCheckBox>
#include <QFile>
#include <QFileInfo>
#include <QDialog>
#include <QDialogButtonBox>
#include <QEventLoop>
#include <QLabel>
#include <QLineEdit>
#include <QTextStream>
#include <QVBoxLayout>

#include <qt6keychain/keychain.h>

namespace {
constexpr const char *kKey = "sudo";

void execJobBlocking(QKeychain::Job &job)
{
    QEventLoop loop;
    QObject::connect(&job, &QKeychain::Job::finished, &loop, &QEventLoop::quit);
    job.setAutoDelete(false);
    job.start();
    loop.exec();
}

// sudo passes only the prompt to askpass, not the command. But our
// parent *is* the sudo process, so read its cmdline and strip sudo's
// own options to recover what will actually run.
QString parentCommand()
{
    QFile f(QStringLiteral("/proc/%1/cmdline").arg(getppid()));
    if (!f.open(QIODevice::ReadOnly)) {
        return {};
    }
    const auto args = QString::fromUtf8(f.readAll()).split(QChar::Null, Qt::SkipEmptyParts);
    if (args.isEmpty() || QFileInfo(args.at(0)).fileName() != QStringLiteral("sudo")) {
        return {};
    }
    static const QStringList takesArg{QStringLiteral("-u"), QStringLiteral("-g"), QStringLiteral("-p"),
                                      QStringLiteral("-C"), QStringLiteral("-D"), QStringLiteral("-R"),
                                      QStringLiteral("-T"), QStringLiteral("-U"), QStringLiteral("-h"),
                                      QStringLiteral("--user"), QStringLiteral("--group"),
                                      QStringLiteral("--prompt"), QStringLiteral("--chdir"),
                                      QStringLiteral("--command-timeout"), QStringLiteral("--host"),
                                      QStringLiteral("--other-user"), QStringLiteral("--role"),
                                      QStringLiteral("--type")};
    int i = 1;
    for (; i < args.size(); ++i) {
        const QString &arg = args.at(i);
        if (arg == QStringLiteral("--")) {
            ++i;
            break;
        }
        if (!arg.startsWith(QLatin1Char('-')) || arg == QStringLiteral("-")) {
            break;
        }
        if (takesArg.contains(arg)) {
            ++i; // skip the option's value too
        }
    }
    return args.mid(i).join(QLatin1Char(' '));
}

QString readCached()
{
    if (!QKeychain::isAvailable()) {
        return {};
    }
    QKeychain::ReadPasswordJob job(QApplication::applicationName());
    job.setKey(kKey);
    execJobBlocking(job);
    return job.error() == QKeychain::NoError ? job.textData() : QString{};
}
} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("agentaskpass"));

    // Don't dump core while a password is on screen.
    struct rlimit rlim {};
    rlim.rlim_cur = rlim.rlim_max = 0;
    setrlimit(RLIMIT_CORE, &rlim);

    const QString prompt = argc > 1 ? QString::fromUtf8(argv[1]) : QStringLiteral("Password: ");
    const QString cached = readCached();
    const bool keychainAvailable = QKeychain::isAvailable();

    QDialog dialog;
    dialog.setWindowTitle(QStringLiteral("sudo"));
    dialog.setMinimumSize(440, 190);
    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(12);
    layout->addWidget(new QLabel(prompt, &dialog));
    const QString command = parentCommand();
    if (!command.isEmpty()) {
        auto *commandLabel = new QLabel(QStringLiteral("Command: %1").arg(command), &dialog);
        commandLabel->setWordWrap(true);
        layout->addWidget(commandLabel);
    }
    auto *edit = new QLineEdit(&dialog);
    edit->setEchoMode(QLineEdit::Password);
    edit->setText(cached);
    // Select the pre-fill so typing replaces it instead of appending.
    edit->selectAll();
    edit->setFocus();
    layout->addWidget(edit);
    auto *remember = new QCheckBox(QStringLiteral("Remember password"), &dialog);
    remember->setVisible(keychainAvailable);
    remember->setChecked(!cached.isEmpty());
    layout->addWidget(remember);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted || edit->text().isEmpty()) {
        return 1;
    }
    const QString password = edit->text();

    if (keychainAvailable) {
        if (remember->isChecked()) {
            QKeychain::WritePasswordJob job(QApplication::applicationName());
            job.setKey(kKey);
            job.setTextData(password);
            execJobBlocking(job);
        } else if (!cached.isEmpty()) {
            QKeychain::DeletePasswordJob job(QApplication::applicationName());
            job.setKey(kKey);
            execJobBlocking(job);
        }
    }

    QTextStream(stdout) << password << '\n';
    return 0;
}
