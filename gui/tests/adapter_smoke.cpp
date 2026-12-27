#include "bookstore_adapter.hpp"
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;
static void require(bool condition,const char *name) {
    if(!condition) throw std::runtime_error(name);
    std::cout << "[PASS] " << name << '\n';
}
static bool contains(const CommandResult &result,const std::string &value) {
    return result.success && result.output.find(value)!=std::string::npos;
}

int main() {
    if (fs::directory_iterator(fs::current_path()) != fs::directory_iterator()) {
        std::cerr << "Refusing to test in a non-empty data directory.\n";
        return 2;
    }
    try {
        BookstoreAdapter a;
        require(a.sessionDepth()==0 && a.currentPrivilege()==0,"initial guest");
        require(!a.showBooks().success,"guest cannot browse");
        require(!a.login("root","wrong").success,"invalid password");
        require(a.registerUser("customer","p123","Customer").success,"guest register");
        require(!a.registerUser("customer","p123","Customer").success,"duplicate register");
        require(a.login("root","sjtu").success && a.currentPrivilege()==7,"root login");
        require(a.addUser("staff","p123","3","Staff").success,"create staff");
        require(a.selectBook("GUI001").success && a.selectedISBN()=="GUI001","select or create");
        require(a.modifyBook({{"name","Algorithms"},{"author","Cormen"},
            {"keyword","CS|Algorithm"},{"price","12.00"}}).success,"edit fields");
        require(!a.modifyBook({{"keyword","CS|CS"}}).success,"reject duplicate keywords");
        require(a.importStock(10,"100.00").success,"import stock");
        require(contains(a.searchBooks("ISBN","GUI001"),"\t12.00\t10"),"ISBN query");
        require(contains(a.searchBooks("name","Algorithms"),"GUI001"),"name query");
        require(contains(a.searchBooks("author","Cormen"),"GUI001"),"author query");
        require(contains(a.searchBooks("keyword","CS"),"GUI001"),"keyword query");
        require(!a.searchBooks("keyword","CS|Algorithm").success,"reject multiple query keywords");
        require(a.switchUser("staff").success && a.currentPrivilege()==3,"switch to staff");
        require(a.selectedISBN().empty(),"new session has no selected book");
        require(a.addUser("temp","p123","1","Temp").success,"staff adds customer");
        require(!a.addUser("invalid","p123","3","Invalid").success,"staff privilege boundary");
        require(!a.finance().success && !a.systemLog().success,"staff cannot view reports");
        require(a.selectBook("GUI001").success,"staff selects existing book");
        require(a.modifyBook({{"ISBN","GUI002"},{"name","DataStructures"}}).success,"rename ISBN");
        require(a.switchUser("customer").success && a.currentPrivilege()==1,"switch to customer");
        require(!a.switchUser("root").success,"customer cannot switch to root without password");
        require(!a.selectBook("DENIED").success && !a.importStock(1,"1.00").success,
            "customer cannot manage inventory");
        require(!a.deleteUser("temp").success,"customer cannot delete accounts");
        require(!a.buyBook("GUI002",11).success,"reject excessive quantity");
        require(contains(a.buyBook("GUI002",2),"24.00"),"purchase with actual amount");
        require(contains(a.showBooks(),"\t12.00\t8"),"stock after purchase");
        require(a.changePassword("customer","p123","p456").success,"change password");
        require(a.logout().success && a.currentPrivilege()==3,"restore staff session");
        require(a.selectedISBN()=="GUI002","restore selected ISBN");
        require(a.logout().success && a.currentPrivilege()==7,"restore root session");
        require(a.selectedISBN()=="GUI002","rename propagated to root selection");
        require(contains(a.finance(),"+ 24.00 - 100.00"),"finance all");
        require(contains(a.finance("1"),"+ 24.00 - 0.00"),"finance last transaction");
        require(a.finance("0").success && !a.finance("3").success,"finance count boundaries");
        require(a.financeReport().success && !a.financeReport().output.empty(),"finance report");
        require(a.employeeReport().success && !a.employeeReport().output.empty(),"employee report");
        require(a.systemLog().success && !a.systemLog().output.empty(),"system log");
        require(!a.deleteUser("root").success,"reject deleting active account");
        require(a.changePassword("customer","","p789",true).success,"administrator reset");
        require(a.deleteUser("temp").success,"administrator delete");
        require(!a.switchUser("temp","p123").success,"deleted user cannot login");
        require(a.logout().success && a.sessionDepth()==0,"clear session");
        require(!a.login("customer","p456").success && a.login("customer","p789").success,
            "reset password takes effect");
        require(a.logout().success,"final logout");
        require(a.execute("quit").success,"quit");
    } catch(const std::exception &e) {
        std::cerr << "[FAIL] " << e.what() << '\n'; return 1;
    }
    std::cout << "All adapter smoke tests passed.\n";
    return 0;
}
