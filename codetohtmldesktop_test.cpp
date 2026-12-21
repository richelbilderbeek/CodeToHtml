// Tests all classes and dialogs, used to measure the code coverage.
// The Boost.Test tests in CodeToHtmlConsoleTest test the core classes too.
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <boost/shared_ptr.hpp>

#include <QApplication>
#include <QDir>
#include <QKeyEvent>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTimer>

#include "codetohtml.h"
#include "codetohtmldialog.h"
#include "codetohtmlfile.h"
#include "codetohtmlfiletypes.h"
#include "codetohtmlfoldertypes.h"
#include "codetohtmlfooter.h"
#include "codetohtmlheader.h"
#include "codetohtmlinfo.h"
#include "codetohtmlmenudialog.h"
#include "codetohtmlreplacer.h"
#include "codetohtmlsnippettypes.h"
#include "codetohtmltechinfo.h"
#include "codetohtmlversion.h"
#include "qtcodetohtmlmaindialog.h"
#include "qtcodetohtmlmenudialog.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

using namespace ribi::c2h;

void save(const std::string& filename, const std::vector<std::string>& lines)
{
  std::ofstream f(filename);
  for (const auto& s: lines) f << s << '\n';
}

///Create the folders and files to convert
void create_files()
{
  QDir().mkpath("ToolProject/sub");
  save("ToolProject/ToolProject.pro", { "QT += core gui", "LIBS += -lboost_system -lwt", "QMAKE_CXXFLAGS += -std=c++11", "SOURCES += main.cpp" });
  save("ToolProject/ToolProjectConsole.pro", { "QT -= gui", "SOURCES += main.cpp" });
  save("ToolProject/ToolProjectPlain.pro", { "SOURCES += main.cpp" });
  save("ToolProject/ToolProject.pri", { "SOURCES += main.cpp" });
  save("ToolProject/AnotherProject.pri", { "SOURCES += main.cpp" });
  save("ToolProject/main.cpp", { "#include <iostream>", "int main() { std::cout << \"Hello\"; }", "", "" });
  save("ToolProject/main.h", { "#include <string>" });
  save("ToolProject/other.cpp", { "int f() { return 0; }" });
  save("ToolProject/build.sh", { "qmake" });
  save("ToolProject/clean.sh", { "rm *.o" });
  save("ToolProject/a.py", { "print('a')" });
  save("ToolProject/b.py", { "print('b')" });
  save("ToolProject/ui_main.h", { "" });
  save("ToolProject/qrc_main.cpp", { "" });
  save("ToolProject/moc_main.cpp", { "" });
  save("ToolProject/main_plugin_import.cpp", { "" });
  save("ToolProject/readme.txt", { "Read me" });
  QDir().mkpath("CppCode");
  save("CppCode/main.cpp", { "int main() {}" });
  QDir().mkpath("SongText/sub");
  save("SongText/lyrics.txt", { "La la la" });
  save("SongText/sub/more.txt", { "La la la la" });
  save("SongText/License.txt", { "GPL" });
  save("SongText/sub/script.sh", { "echo 'La la la'" });
  save("image.png", { "Not really an image" });
  save("Licence.txt", { "GPL" });
}

void test_helpers()
{
  check(IsTidyInstalled(), "tidy must be installed");
  check(IsCleanHtml( { "<!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.0 Strict//EN\" \"http://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd\">",
    "<html xmlns=\"http://www.w3.org/1999/xhtml\" lang=\"en\" xml:lang=\"en\"><head><title>T</title></head><body><p>OK</p></body></html>" } ),
    "Clean HTML");
  check(!IsCleanHtml( { "<p><ul>" } ), "Incorrect HTML");

  const std::vector<std::string> sorted = SortFiles(
    { "z.sh", "b.py", "a.sh", "x.cpp", "a.py", "y.h", "y.cpp", "q.pri", "p.pri", "b.pro", "a.pro", "readme.txt" }
  );
  check(sorted.front() == "a.pro", "Project files first");
  check(SortFiles( { "a.pro", "q.pri" } ).front() == "a.pro", "Project files before project include files");
  check(GetSortedFilesInFolder("ToolProject").size() > 5, "Get the sorted files in a folder");
  check(FilterFiles( { "a_plugin_import.cpp", "a.cpp" } ).size() == 1, "Filter files");
}

void test_types()
{
  const FileTypes t;
  for (const FileType type: t.GetAllFileTypes())
  {
    check(t.StrToFileType(t.FileTypeToStr(type)) == type, "File type to string and back");
    check(t.CanStrToFileType(t.FileTypeToStr(type)), "Valid file type");
  }
  check(!t.CanStrToFileType("nonsense"), "Invalid file type");
  check(t.DeduceFileType("a.pri") == FileType::pri, "Deduce .pri");
  check(t.DeduceFileType("License.txt") == FileType::license_txt, "Deduce license");
  check(t.DeduceFileType("a.py") == FileType::py, "Deduce .py");
  check(t.DeduceFileType("a") == FileType::txt, "Deduce other");

  for (const SnippetType type: SnippetTypes::GetAllSnippetTypes())
  {
    check(SnippetTypes::StrToSnippetType(SnippetTypes::SnippetTypeToStr(type)) == type, "Snippet type to string and back");
    check(SnippetTypes::CanStrToSnippetType(SnippetTypes::SnippetTypeToStr(type)), "Valid snippet type");
  }
  check(!SnippetTypes::CanStrToSnippetType("nonsense"), "Invalid snippet type");

  check(FolderTypes::DeduceFolderType("ToolProject") == FolderType::pro, "A folder with a project file");
  check(FolderTypes::DeduceFolderType("CppCode") == FolderType::pro, "A folder with code");
  check(FolderTypes::DeduceFolderType("SongText") == FolderType::txt, "A folder with text");
}

void test_header_and_file()
{
  for (const std::string s: { "", "CppX", "SongX", "ToolX", "ProjectX", "Other" })
  {
    check(!Header::ToHtml(HeaderType::cpp, s).empty(), "Header in HTML");
    check(!Header::ToMarkdown(HeaderType::cpp, s).empty(), "Header in Markdown");
  }
  check(!Footer::ToHtml().empty(), "Footer");
  for (const std::string s: { "ToolProject/ToolProject.pro", "ToolProject/ToolProject.pri",
    "ToolProject/a.py", "ToolProject/build.sh", "ToolProject/readme.txt", "ToolProject/main.cpp", "image.png" })
  {
    check(!boost::shared_ptr<File>(new File(s))->GetHtml().empty(), "Convert file " + s);
  }
  check(!boost::shared_ptr<File>(new File("ToolProject/main.cpp", FileType::txt))->GetHtml().empty(), "Convert a file as text");
  check(boost::shared_ptr<File>(new File("Licence.txt"))->GetHtml().empty(), "A license is not converted");
}

void test_dialog()
{
  const Dialog d;
  check(!d.FileToHtml("ToolProject/main.cpp").empty(), "Convert a file");
  check(!d.FolderToHtml("ToolProject").empty(), "Convert a project folder");
  check(!d.FolderToHtml("SongText").empty(), "Convert a text folder");
  check(!d.SnippetToHtml( { "int main() {}" }, SnippetType::cpp).empty(), "Convert a C++ snippet");
  check(!d.SnippetToHtml( { "Hello" }, SnippetType::text).empty(), "Convert a text snippet");
  check(d.ExtractPageName("/home/me/ToolProject") == "ToolProject", "Extract the page name");
  check(d.ExtractPageName("main.cpp").empty(), "No page name");

  const boost::shared_ptr<const Info> info(new Info);
  check(info->ToHtml("CppAbcFile").size() > 1, "Info about a known page");
  check(info->ToHtml("nonsense").size() == 1, "Info about an unknown page");
  check(!Info::GetVersionHistory().empty(), "Info version history");

  for (const FileType type: { FileType::cpp, FileType::pri, FileType::pro, FileType::py, FileType::sh, FileType::txt })
  {
    check(Replacer().ToHtml( { "int main() { return 0; }" }, type).size() == 1, "Replacer");
  }
}

void test_version()
{
  using namespace ribi::c2h::Version;
  for (const std::string& s: {
    GetBoostVersion(), GetGccVersion(), GetLubuntuVersion(), GetLubuntuVersionCodename(),
    GetQtVersion(), GetQtCreatorVersion(), GetStlVersion(), GetUbuntuVersion(),
    GetUbuntuVersionCodename(), GetVirtualBoxVersion(), GetWineVersion(), GetWtVersion() })
  {
    check(!s.empty(), "A version is not empty");
  }
  check(RunCommand("ls").size() > 0, "Run a command");
  check(RunCommand("this_command_does_not_exist").empty(), "Run a command that fails");
  check(GetKeyValue( { "A=1", "DISTRIB_RELEASE=20.04" }, "DISTRIB_RELEASE") == "20.04", "Get a value");
  check(GetKeyValue( { "A=1" }, "DISTRIB_RELEASE") == "unknown", "Get an absent value");
  check(GetQtCreatorVersion( { "Something", "Qt Creator 4.11.0 based on Qt 5.12.8" } ) == "4.11.", "Get the Qt Creator version");
  check(GetQtCreatorVersion( { "Something" } ) == "unknown", "No Qt Creator version");
  check(GetFirstWord( { "6.1.38r153438 something" } ) == "6.1.38r153438", "Get the first word");
  check(GetFirstWord( { } ) == "unknown", "No first word");
  check(GetWineVersion( { "wine-6.0.3" } ) == "6.0.3", "Get the Wine version");
  check(GetWineVersion( { "nonsense" } ) == "unknown", "No Wine version");
}

void test_menu_dialog(const std::string& argv0)
{
  CodeToHtmlMenuDialog d;
  check(d.Execute( { argv0 } ) == 1, "Run without a source");
  check(d.Execute( { argv0, "a", "b" } ) == 1, "Run with too many sources");
  check(d.Execute( { argv0, "nonsense" } ) == 1, "Run with an absent source");
  check(d.Execute( { argv0, "." } ) == 1, "Run with a source without a name");
  check(d.Execute( { argv0, "ToolProject/main.cpp" } ) == 0, "Convert a file");
  check(d.Execute( { argv0, "ToolProject" } ) == 0, "Convert a folder");
  d.GetHelp();
  check(!d.GetVersionHistory().empty(), "Version history");
}

void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer;
  QObject::connect(timer, &QTimer::timeout,
    []()
    {
      if (QWidget * const w = QApplication::activeModalWidget()) { w->close(); }
    }
  );
  timer->start(100);
}

void press_key(QWidget& w, const Qt::Key key)
{
  QKeyEvent e(QEvent::KeyPress, key, Qt::NoModifier);
  QApplication::sendEvent(&w, &e);
}

void test_qt_main_dialog()
{
  QtCodeToHtmlMainDialog d;
  d.show();
  QTabWidget * const tab_source = d.findChild<QTabWidget*>("tab_source");
  QPushButton * const button = d.findChild<QPushButton*>("button_convert");
  QLineEdit * const edit_source = d.findChild<QLineEdit*>("edit_source");
  QPlainTextEdit * const edit_html = d.findChild<QPlainTextEdit*>("edit_html");

  //Snippet
  tab_source->setCurrentIndex(0);
  d.findChild<QPlainTextEdit*>("edit_source_snippet")->setPlainText("int main()\n{\n}\n");
  button->click();
  check(!edit_html->toPlainText().isEmpty(), "Convert a snippet");

  //File, folder, absent source
  tab_source->setCurrentIndex(1);
  edit_source->setText(QDir::current().absoluteFilePath("ToolProject/main.cpp"));
  button->click();
  edit_source->setText(QDir::current().absoluteFilePath("ToolProject"));
  button->click();
  tab_source->setCurrentIndex(0);
  tab_source->setCurrentIndex(1);
  edit_source->setText("nonsense");
  check(!button->isEnabled(), "Cannot convert an absent source");
  tab_source->setCurrentIndex(0);
  tab_source->setCurrentIndex(1);
  //The source is removed after selecting it
  edit_source->setText(QDir::current().absoluteFilePath("CppCode/main.cpp"));
  QFile::remove("CppCode/main.cpp");
  button->click();
  check(!button->isEnabled(), "Cannot convert a removed source");

  press_key(d, Qt::Key_A);
  check(d.isVisible(), "Another key does not close the dialog");
  press_key(d, Qt::Key_Escape);
  check(!d.isVisible(), "Escape closes the dialog");
}

void test_qt_menu_dialog()
{
  QtCodeToHtmlMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_start")->click();
  d.findChild<QPushButton*>("button_test_1")->click();
  check(d.findChild<QPushButton*>("button_test_1")->text() == "PASSED!", "All info pages are valid HTML");
  d.findChild<QPushButton*>("button_test_2")->click();
  d.findChild<QPushButton*>("button_test_3")->click();
  press_key(d, Qt::Key_A);
  check(d.isVisible(), "Another key does not close the menu");
  press_key(d, Qt::Key_Escape);
  check(!d.isVisible(), "Escape closes the menu");
  d.show();
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  QApplication app(argc, argv);
  const std::string argv0 = QCoreApplication::applicationFilePath().toStdString();

  //Work in a temporary folder, as files are created
  const QTemporaryDir folder;
  const QString original_folder = QDir::currentPath();
  QDir::setCurrent(folder.path());
  create_files();

  test_helpers();
  test_types();
  test_header_and_file();
  test_dialog();
  test_version();
  test_menu_dialog(argv0);

  close_modal_dialogs_regularly();
  test_qt_main_dialog();
  test_qt_menu_dialog();

  QDir::setCurrent(original_folder);
  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
