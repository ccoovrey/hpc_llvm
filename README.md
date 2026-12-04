# HPC LLVM LibTool Project

The LLVM LibTool does the following:

* **code analysis** for cpp source file with print out of: name, number of arguments, number of statements in function body, number of loops in the function body, number of times function is called within source file and unroll factor.
* **loop unrolling** for cpp source file is passed as a command line argument to the LibTool (--unroll-factor), loop factor is shown within the print out.

Testing the LibTool on the command line, I didn't see any limitations using the source file cg.cpp as a test candidate.



## Environment Setup

To build on Ubuntu, you need to do the following:

```bash
# git clone, build and install CMake 4.5
git clone https://github.com/Kitware/CMake.git
cd CMake
./bootstrap
make 
# get rid of any previous cmake
sudo apt remove cmake
sudo rm /usr/bin/cmake 

# reinstall cmake
sudo make install

# install llvm and clang
sudo apt install libclang-18-dev llvm-18-dev
```

## LibTool Setup and Runs

```bash
# to make the lib tool
cd hpc_llvm

rm -rf build

cmake -S . -B build -DLLVM_DIR=/usr/lib/llvm-18/lib/cmake/llvm -DClang_DIR=/usr/lib/llvm-18/lib/cmake/clang 

cmake -S . -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

cmake --build build

# to run lib tool
cd build
./llvm_tool --unroll-factor=4 -p . ../src/cg.cpp
```

