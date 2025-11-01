#include <windows.h>
#include <wininet.h>
#include <iostream>
#include <string>
#include <sstream>

#pragma comment(lib, "wininet.lib")

class OllamaWrapper {
private:
    std::string httpPost(const std::string& endpoint, const std::string& data) {
        HINTERNET hInternet = InternetOpenA("OllamaWrapper", INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
        if (!hInternet) return "";
        
        HINTERNET hConnect = InternetConnectA(hInternet, "localhost", 11434, NULL, NULL, INTERNET_SERVICE_HTTP, 0, 0);
        if (!hConnect) {
            InternetCloseHandle(hInternet);
            return "";
        }
        
        HINTERNET hRequest = HttpOpenRequestA(hConnect, "POST", endpoint.c_str(), NULL, NULL, NULL, 0, 0);
        if (!hRequest) {
            InternetCloseHandle(hConnect);
            InternetCloseHandle(hInternet);
            return "";
        }
        
        const char* headers = "Content-Type: application/json\r\n";
        HttpSendRequestA(hRequest, headers, strlen(headers), (LPVOID)data.c_str(), data.length());
        
        std::string response;
        char buffer[4096];
        DWORD bytesRead;
        while (InternetReadFile(hRequest, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) {
            response.append(buffer, bytesRead);
        }
        
        InternetCloseHandle(hRequest);
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return response;
    }
    
public:
    std::string generate(const std::string& model, const std::string& prompt) {
        std::ostringstream json;
        json << "{\"model\":\"" << model << "\",\"prompt\":\"" << prompt << "\",\"stream\":false}";
        return httpPost("/api/generate", json.str());
    }
    
    std::string chat(const std::string& model, const std::string& message) {
        std::ostringstream json;
        json << "{\"model\":\"" << model << "\",\"messages\":[{\"role\":\"user\",\"content\":\"" << message << "\"}],\"stream\":false}";
        return httpPost("/api/chat", json.str());
    }
    
    std::string listModels() {
        return httpPost("/api/tags", "{}");
    }
};

int main(int argc, char* argv[]) {
    OllamaWrapper ollama;
    
    if (argc < 2) {
        std::cout << "Usage: ollama <command> [args]\n";
        std::cout << "Commands:\n";
        std::cout << "  list - List models\n";
        std::cout << "  run <model> <prompt> - Generate\n";
        std::cout << "  chat <model> <message> - Chat\n";
        return 1;
    }
    
    std::string command = argv[1];
    
    if (command == "list") {
        std::cout << ollama.listModels() << std::endl;
    }
    else if (command == "run" && argc >= 4) {
        std::cout << ollama.generate(argv[2], argv[3]) << std::endl;
    }
    else if (command == "chat" && argc >= 4) {
        std::cout << ollama.chat(argv[2], argv[3]) << std::endl;
    }
    
    return 0;
}