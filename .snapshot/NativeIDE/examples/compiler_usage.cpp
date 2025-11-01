#include "../include/compiler_integration.h"
#include "../include/ide_utils.h"
#include <iostream>

int main() {
    // Initialize compiler integration
    std::wstring toolchainPath = L"C:\\MinGW";
    CompilerIntegration compiler(toolchainPath);
    
    if (!compiler.Initialize()) {
        std::wcout << L"Failed to initialize compiler integration" << std::endl;
        return 1;
    }
    
    // Show available compilers
    std::wcout << L"Available compilers:" << std::endl;
    auto compilers = compiler.GetAvailableCompilers();
    for (const auto& comp : compilers) {
        std::wcout << L"- " << comp << L" (version: " << compiler.GetCompilerVersion(comp) << L")" << std::endl;
    }
    
    // Import source files from a directory
    std::vector<std::wstring> sourceFiles;
    std::wstring projectDir = L"C:\\MyProject";
    
    if (compiler.ImportSourceFiles(projectDir, sourceFiles)) {
        std::wcout << L"\nFound " << sourceFiles.size() << L" source files:" << std::endl;
        for (const auto& file : sourceFiles) {
            std::wstring detectedCompiler = compiler.DetectCompilerForFile(file);
            std::wcout << L"- " << file << L" (compiler: " << detectedCompiler << L")" << std::endl;
        }
    }
    
    // Compile a single file
    if (!sourceFiles.empty()) {
        std::wstring sourceFile = sourceFiles[0];
        std::wstring outputFile = L"output.exe";
        std::vector<std::wstring> flags = {L"-O2", L"-Wall"};
        
        std::wcout << L"\nCompiling " << sourceFile << L"..." << std::endl;
        CompileResult result = compiler.CompileFile(sourceFile, outputFile, flags);
        
        if (result.exit_code == 0) {
            std::wcout << L"Compilation successful!" << std::endl;
        } else {
            std::wcout << L"Compilation failed!" << std::endl;
            std::wcout << L"Errors: " << IDEUtils::StringToWString(result.errors) << std::endl;
        }
    }
    
    return 0;
}