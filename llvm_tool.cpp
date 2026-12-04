// llvm lib tool
#include "clang/AST/ASTConsumer.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendActions.h"
#include "clang/Rewrite/Core/Rewriter.h"
#include "clang/Tooling/CommonOptionsParser.h"
#include "clang/Tooling/Tooling.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/raw_ostream.h"

#include <map>
#include <string>
#include <vector>

using namespace std;
using namespace clang;
using namespace clang::driver;
using namespace clang::tooling;
using namespace llvm;

static cl::OptionCategory MyToolCategory("LLVM LibTool options");

// loop unrolling method
static cl::opt<unsigned> UnrollFactor(
    "unroll-factor",
    cl::desc("Loop unroll factor (must evenly divide loop iteration count)"),
    cl::value_desc("factor"),
    cl::init(1),
    cl::cat(MyToolCategory));

// start of namespace
namespace {

// this struct puts out the output metrics to be seen
struct FunctionMetrics {
  std::string Name;
  const FunctionDecl *CanonicalDecl = nullptr;
  unsigned NumArgs = 0;
  unsigned NumStatements = 0;
  unsigned NumLoops = 0;
  unsigned NumCalls = 0;
};

// here we have visitor classes
// visitor that counts statements and loops inside a function body
class BodyStatsVisitor : public RecursiveASTVisitor<BodyStatsVisitor> {
public:
  explicit BodyStatsVisitor(const Stmt *Body) : Body(Body) {}

  unsigned getStatementCount() const { return StatementCount; }
  unsigned getLoopCount() const { return LoopCount; }

  bool VisitStmt(Stmt *S) {
    if (!S)
      return true;

    // here statements inside the body are counted
    if (S != Body) {
      ++StatementCount;
    }

    if (isa<ForStmt>(S) || isa<CXXForRangeStmt>(S) || isa<WhileStmt>(S) ||
        isa<DoStmt>(S)) {
      ++LoopCount;
    }

    return true;
  }

private:
  const Stmt *Body;
  unsigned StatementCount = 0;
  unsigned LoopCount = 0;
};

// visitor that collects function definitions, argument counts and body stats
class FunctionInfoVisitor
    : public RecursiveASTVisitor<FunctionInfoVisitor> {
public:
  std::vector<FunctionMetrics> &getFunctions() { return Functions; }

  bool VisitFunctionDecl(FunctionDecl *FD) {
    if (!FD || !FD->isThisDeclarationADefinition() || !FD->hasBody())
      return true;

    FunctionMetrics Info;
    Info.Name = FD->getNameAsString();
    Info.CanonicalDecl = FD->getCanonicalDecl();
    Info.NumArgs = FD->getNumParams();

    BodyStatsVisitor BodyVisitor(FD->getBody());
    BodyVisitor.TraverseStmt(FD->getBody());

    Info.NumStatements = BodyVisitor.getStatementCount();
    Info.NumLoops = BodyVisitor.getLoopCount();

    Functions.push_back(std::move(Info));
    return true;
  }

private:
  std::vector<FunctionMetrics> Functions;
};

// visitor counts direct call expressions per function declaration
class CallSiteVisitor : public RecursiveASTVisitor<CallSiteVisitor> {
public:
  const std::map<const FunctionDecl *, unsigned> &getCallCounts() const {
    return CallCounts;
  }

  bool VisitCallExpr(CallExpr *CE) {
    if (!CE)
      return true;

    if (const FunctionDecl *Callee = CE->getDirectCallee()) {
      ++CallCounts[Callee->getCanonicalDecl()];
    }

    return true;
  }

private:
  std::map<const FunctionDecl *, unsigned> CallCounts;
};

// consumer class for function analysis
class FunctionAnalysisConsumer : public ASTConsumer {
public:
  explicit FunctionAnalysisConsumer(unsigned UnrollFactor)
      : UnrollFactor(UnrollFactor) {}

  void HandleTranslationUnit(ASTContext &Ctx) override {
    TranslationUnitDecl *TU = Ctx.getTranslationUnitDecl();

    FunctionInfoVisitor FuncVisitor;
    FuncVisitor.TraverseDecl(TU);

    CallSiteVisitor CallVisitor;
    CallVisitor.TraverseDecl(TU);

    const auto &CallCounts = CallVisitor.getCallCounts();
    for (auto &Func : FuncVisitor.getFunctions()) {
      auto It = CallCounts.find(Func.CanonicalDecl);
      if (It != CallCounts.end()) {
        Func.NumCalls = It->second;
      }

      outs() << "Function: " << Func.Name << "\n"
             << "  Arguments:  " << Func.NumArgs << "\n"
             << "  Statements: " << Func.NumStatements << "\n"
             << "  Loops:      " << Func.NumLoops << "\n"
             << "  Calls:      " << Func.NumCalls << "\n"
             << "  Unroll Factor: " << UnrollFactor << "\n";
    }
  }

private:
  unsigned UnrollFactor;
};

// action class for function analysis
class FunctionAnalysisAction : public ASTFrontendAction {
public:
  explicit FunctionAnalysisAction(unsigned UnrollFactor)
      : UnrollFactor(UnrollFactor) {}

  std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance &CI,
                                                 StringRef file) override {
    (void)CI;
    (void)file;
    return std::make_unique<FunctionAnalysisConsumer>(UnrollFactor);
  }

private:
  unsigned UnrollFactor;
};

// action factory class for unroll
class UnrollActionFactory : public FrontendActionFactory {
public:
  explicit UnrollActionFactory(unsigned UnrollFactor)
      : UnrollFactor(UnrollFactor) {}

  std::unique_ptr<FrontendAction> create() override {
    return std::make_unique<FunctionAnalysisAction>(UnrollFactor);
  }

private:
  unsigned UnrollFactor;
};

}
// end of namespace


int main(int argc, const char **argv) {

  // parse command-line args passed to code
  auto ExpectedParser = CommonOptionsParser::create(argc, argv, MyToolCategory);

  if (!ExpectedParser) {
    errs() << ExpectedParser.takeError();
    return 1;
  }

  if (UnrollFactor == 0) {
    errs() << "Error: --unroll-factor must be greater than 0.\n";
    return 1;
  }

  // new LibTooling instance
  CommonOptionsParser &op = ExpectedParser.get();
  ClangTool Tool(op.getCompilations(), op.getSourcePathList());

  UnrollActionFactory Factory(UnrollFactor.getValue());

  // run LibTool
  return Tool.run(&Factory);
}
