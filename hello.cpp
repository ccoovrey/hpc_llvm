/*                                                                                            
 *  The simplest LibTool                                                                      
*/

#include "clang/Frontend/FrontendActions.h"
#include "clang/Tooling/CommonOptionsParser.h"
#include "clang/Tooling/Tooling.h"

using namespace std;
using namespace clang;
using namespace clang::driver;
using namespace clang::tooling;
using namespace llvm;

static cl::OptionCategory MyToolCategory("Hello World options");

int main(int argc, const char **argv) {

  // parse command-line args passed to your code                                              
  auto ExpectedParser = CommonOptionsParser::create(argc, argv, MyToolCategory);

  if (!ExpectedParser) {
    llvm::errs() << ExpectedParser.takeError();
    return 1;
  }

  // create a new LibTooling instance             
  CommonOptionsParser &op = ExpectedParser.get();                                            
  ClangTool Tool(op.getCompilations(), op.getSourcePathList());

  // run the LibTool                                                                          
  // the tool creates a new FrontEndAction that just checks the syntax of the input file      
  // need the return value to send to LLVM                                                    
  int result = Tool.run(newFrontendActionFactory<SyntaxOnlyAction>().get());

  llvm::outs() << "Hello World!\n";

  // send result to LLVM                                                                      
  return result;
}
