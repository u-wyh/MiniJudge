#include "compiler.h"
#include "comparator.h"
#include "runner.h"
#include "judge_config.h"
#include "config_loader.h"

#include <charconv>
#include <filesystem>
#include <iostream>
#include <map>
#include <string>

using namespace std;

static bool countPairedTests(const filesystem::path& directory,
                             size_t& count,
                             string& errorMessage) {
    enum CaseFile : unsigned { Input = 1, Answer = 2, Pair = Input | Answer };
    map<int, unsigned> numberedFiles;
    error_code error;

    for (filesystem::directory_iterator it(directory, error), end;
         !error && it != end; it.increment(error)) {
        const auto extension = it->path().extension();
        if (extension != ".in" && extension != ".out") {
            continue;
        }

        const string stem = it->path().stem().string();
        int caseId = 0;
        auto parsed = from_chars(stem.data(), stem.data() + stem.size(), caseId);
        if (parsed.ec != errc{} || parsed.ptr != stem.data() + stem.size()
            || caseId <= 0 || to_string(caseId) != stem) {
            continue;
        }

        if (!it->is_regular_file(error)) {
            errorMessage = "Test data is not a regular file: " + it->path().string();
            return false;
        }
        numberedFiles[caseId] |= extension == ".in" ? Input : Answer;
    }
    if (error) {
        errorMessage = "Cannot read problem directory: " + error.message();
        return false;
    }

    count = 0;
    for (const auto& [caseId, files] : numberedFiles) {
        if (static_cast<size_t>(caseId) != count + 1) {
            errorMessage = "Missing test " + to_string(count + 1);
            return false;
        }
        if (files != Pair) {
            errorMessage = "Missing " + to_string(caseId) + (files == Input ? ".out" : ".in");
            return false;
        }
        ++count;
    }
    return true;
}

int main(int argc, char* argv[]) {
    // 支持两种命令格式：
    // 1. 单测试点模式：
    //    ./minijudge source.cpp input.txt answer.txt
    // 2. 多测试点模式：
    //    ./minijudge source.cpp problem_dir
    if (argc != 3 && argc != 4) {
        cerr << "Usage 1: ./minijudge <source.cpp> <input.txt> <answer.txt>" << endl;
        cerr << "Usage 2: ./minijudge <source.cpp> <problem_dir>" << endl;
        return 1;
    }

    string sourceFile = argv[1];

    bool multiCaseMode = (argc == 3);

    string inputFile;
    string answerFile;
    string problemDir;

    size_t caseCount = 0;
    if (multiCaseMode) {
        problemDir = argv[2];
        string errorMessage;
        if (!countPairedTests(problemDir, caseCount, errorMessage)) {
            cout << "Result: CONFIG_ERROR" << endl;
            cout << errorMessage << endl;
            return 1;
        }
        if (caseCount == 0) {
            cout << "Result: No test cases found" << endl;
            return 0;
        }
    } else {
        inputFile = argv[2];
        answerFile = argv[3];
    }

    string tmpDir = "judge_tmp";

    // 创建临时目录，用来存放编译产物和输出文件
    filesystem::create_directories(tmpDir);

    string exeFile = tmpDir + "/main";
    string outputFile = tmpDir + "/output.txt";
    string errorFile = tmpDir + "/error.txt";
    string compileErrorFile = tmpDir + "/compile_error.txt";

    JudgeConfig config;

    if (multiCaseMode) {
        string configFile = problemDir + "/problem.conf";
        if (loadJudgeConfig(configFile, config)) {
            cout << "Config: loaded from " << configFile << endl;
        } else {
            cout << "Config: using default limits" << endl;
        }
    }

    // 第一步：编译用户代码
    bool compileOk = compileCode(sourceFile, exeFile, compileErrorFile);

    if (!compileOk) {
        cout << "Result: CE" << endl;
        cout << "Compile Error saved to " << compileErrorFile << endl;
        return 0;
    }

    cout << "Compile: OK" << endl;

    if (!multiCaseMode) {
        // 单测试点模式
        int timeUsedMs = 0;

        RunResult runResult = runProgram(
            exeFile,
            inputFile,
            outputFile,
            errorFile,
            config,
            timeUsedMs
        );

        if (runResult == RunResult::TLE) {
            cout << "Result: TLE" << endl;
            cout << "Time: " << timeUsedMs << " ms" << endl;
            return 0;
        }

        if (runResult == RunResult::RE) {
            cout << "Result: RE" << endl;
            cout << "Time: " << timeUsedMs << " ms" << endl;
            return 0;
        }

        bool accepted = compareFiles(outputFile, answerFile);

        if (accepted) {
            cout << "Result: AC" << endl;
        } else {
            cout << "Result: WA" << endl;
        string compareMessage = getLastCompareMessage();
        if (!compareMessage.empty()) {
            cout << compareMessage;
        }
        }

        cout << "Time: " << timeUsedMs << " ms" << endl;
        return 0;
    }

    // 多测试点模式
    int totalTimeMs = 0;
    string finalResult = "AC";

    for (size_t caseId = 1; caseId <= caseCount; ++caseId) {
        string caseInputFile = problemDir + "/" + to_string(caseId) + ".in";
        string caseAnswerFile = problemDir + "/" + to_string(caseId) + ".out";

        int timeUsedMs = 0;

        RunResult runResult = runProgram(
            exeFile,
            caseInputFile,
            outputFile,
            errorFile,
            config,
            timeUsedMs
        );

        totalTimeMs += timeUsedMs;

        cout << "Test " << caseId << ": ";

        if (runResult == RunResult::TLE) {
            cout << "TLE";
            finalResult = "TLE";
            cout << " (" << timeUsedMs << " ms)" << endl;
            break;
        }

        if (runResult == RunResult::RE) {
            cout << "RE";
            finalResult = "RE";
            cout << " (" << timeUsedMs << " ms)" << endl;
            break;
        }

        bool accepted = compareFiles(outputFile, caseAnswerFile);

        if (accepted) {
            cout << "AC";
        } else {
            cout << "WA";
            finalResult = "WA";
            cout << " (" << timeUsedMs << " ms)" << endl;

            string compareMessage = getLastCompareMessage();
            if (!compareMessage.empty()) {
                cout << compareMessage;
            }

            break;
        }

        cout << " (" << timeUsedMs << " ms)" << endl;
    }

    cout << "Final: " << finalResult << endl;
    cout << "Total Time: " << totalTimeMs << " ms" << endl;

    return 0;
}
