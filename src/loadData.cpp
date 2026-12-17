#include <algorithm>
#include <fstream>
#include <iostream>
#include <numeric>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

#include "headers/GlobalVars.h"

#ifdef FMT
#include <fmt/core.h>
#include <fmt/ranges.h>
#endif

#include "headers/SSP.h"

using namespace std;



// ------------------------------------------------------------------------------------------------------------------------------------------------------
// GRUPING

// ------------------------------------------------------------------------------------------------------------------------------------------------------
// LOAD FUNCTIONS
// ------------------------------------------------------------------------------------------------------------------------------------------------------

int SSP::laodInstance(string filename) {
    ifstream file(filename);

    if (!file.is_open()) {
        cerr << "Error opening instance file!" << endl;
        exit(1);
    }

    string line;
    getline(file, line);
    while (getline(file, line)) {
        Job tmpJob;
        stringstream ss(line);
        string value;

        getline(ss, value, ';');
        tmpJob.indexJob = stoi(value);

        getline(ss, value, ';');
        tmpJob.indexOperation = stoi(value);

        getline(ss, value, ';');
        tmpJob.indexToolSet = stoi(value);

        getline(ss, value, ';');
        tmpJob.processingTime = stoi(value);

        getline(ss, value, '\n');
        tmpJob.priority = stoi(value);
        numberOfPriorityJobs += tmpJob.priority;

        tmpJob.toolSet = originalToolSets[tmpJob.indexToolSet];
        tmpJob.isGrouped = false;
        tmpJob.isReentrant = false;
        tmpJob.flag = false;

        originalJobs.push_back(tmpJob);
    }

    // ------------------------------------------------------------------------------------------------------------------------------------------------------
    
    // iterate and mark the jobs with operation 1 as reentrant. find the respective job with operation 0 and mark it as reentrant too.
    for (auto &thisJob : originalJobs) {
        if (thisJob.indexOperation == 1) {
            for (auto &otherJob : originalJobs) {
                if (otherJob.indexOperation == 0 && otherJob.indexJob == thisJob.indexJob) {
                    thisJob.isReentrant = true;
                    otherJob.isReentrant = true;
                }
            }
        }
    }
    
    // ------------------------------------------------------------------------------------------------------------------------------------------------------

    // iterate over all the toolSets in the originalJobs
    int ferramentaIndex = 0;
    for (auto &thisJob : originalJobs) {
        for (auto &tool : thisJob.toolSet.tools) {
            if (ferramentas.find(tool) == ferramentas.end()) {
                ferramentas[tool] = ferramentaIndex;
                ferramentNormalizadaXFerramentaReal[ferramentaIndex] = tool;
                ferramentaIndex++;
            }
        }
    }
    numberOfTools = ferramentaIndex;

    // iterate over all iriginalJobs toolsets and create the normalized toolsets
    for (auto &thisJob : originalJobs) {
        ToolSet tmpToolSet;
        tmpToolSet.indexToolSet = thisJob.indexToolSet;
        for (auto &tool : thisJob.toolSet.tools) {
            tmpToolSet.tools.push_back(ferramentas[tool]);
        }
        normalizedToolSets[thisJob.indexToolSet] = tmpToolSet;
        thisJob.toolSetNormalized = normalizedToolSets[thisJob.indexToolSet];
    }
    numberJobsUngrouped = originalJobs.size();
    numberJobs = originalJobs.size();

    file.close();

    // ------------------------------------------------------------------------------------------------------------------------------------------------------

    numberJobs = originalJobs.size();
    capacityMagazine = 80;
    numberTools = ferramentaIndex + 1;
    numberToolsReal = 0;
    for (const auto &[key, value] : originalToolSets) {
        for (const auto &tool : value.tools) {
            if (tool > numberToolsReal) {
                numberToolsReal = tool;
            }
        }
    }
    numberToolsReal++;

    // ------------------------------------------------------------------------------------------------------------------------------------------------------

    // Defaults for the legacy CSV format; loadInstanceParans() overwrites both
    // from the sibling .dat file (DAYS / UNSUPERVISED_MINUTS).
    horizonMinutes = 7 * DAY;
    unsupervisedStart = DAY / 2;

    // ------------------------------------------------------------------------------------------------------------------------------------------------------

    // make a for loop numberTools and push a vector of numberJobs with false
    for (int i = 0; i < numberTools; i++) {
        vector<bool> tmpVector(numberJobs, false);
        toolJob.push_back(tmpVector);
    }

    // iterate of the originalJobs and create the toolJob matrix
    for (auto &thisJob : originalJobs) {
        for (auto &tool : thisJob.toolSetNormalized.tools) {
            toolJob[tool][thisJob.indexJob] = true;
        }
    }

    return 0;
}

int SSP::laodToolSet(string filename) {
    ifstream file(filename);
    int tmpIndex;

    if (filename.find("Beezao") != string::npos) {
        return 0;
    }

    if (!file.is_open()) {
        cerr << "Error opening toolset file!" << endl;
        exit(1);
    }

    string line;
    while (getline(file, line)) {
        stringstream ss(line);
        string value;
        vector<int> lineData;
        ToolSet tmpToolSet;

        getline(ss, value, ';');
        tmpIndex = stoi(value);
        while (getline(ss, value, ';')) {
            if (!value.empty()) {
                lineData.push_back(stoi(value));
            } else {
                break;
            }
        }

        tmpToolSet.indexToolSet = tmpIndex;
        tmpToolSet.tools = lineData;
        originalToolSets[tmpIndex] = tmpToolSet;
    }

    file.close();

    return 0;
}

int SSP::loadInstanceParans(string filename) {
    string datFilename = filename.substr(0, filename.size() - 4) + ".dat";

    std::ifstream file(datFilename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << datFilename << std::endl;
        exit(1);
    }

    std::string line;
    while (std::getline(file, line)) {
        size_t spacePos = line.find(' ');
        if (spacePos != std::string::npos) {
            std::string key = line.substr(0, spacePos);
            std::string value = line.substr(spacePos + 1);


            if (key == "CAPACITY") {
                capacityMagazine = std::stoi(value);
            } else if (key == "MACHINES") {
                numberMachines = std::stoi(value);
            } else if (key == "DAYS") {
                horizonMinutes = std::stoi(value) * DAY;
            } else if (key == "UNSUPERVISED_MINUTS") {
                unsupervisedStart = std::stoi(value);
            }
        }
    }

    file.close();
    return 0;  
}

// ------------------------------------------------------------------------------------------------------------------------------------------------------

void SSP::groupJobs() {
    std::vector<int> indicesToDelete;
    
    for (size_t i = 0; i < originalJobs.size(); ++i) {
        auto &thisJob = originalJobs[i];
        if (thisJob.indexOperation == 0) {
            for (size_t j = 0; j < originalJobs.size(); ++j) {
                auto &otherJob = originalJobs[j];
                if (otherJob.indexOperation == 1 && otherJob.indexJob == thisJob.indexJob) {
                    // op 0 first: the report printers read processingTimes[0] as op 0's time
                    thisJob.processingTimes = {thisJob.processingTime, otherJob.processingTime};
                    thisJob.toolSets = {thisJob.toolSet, otherJob.toolSet};
                    // mesma coisa nos ids normalizados: é a numeração que o resto do
                    // solver usa (toolJob, KTNS), e a única em que dá para comparar
                    // ferramentas de jobs diferentes
                    thisJob.toolSetsNormalized = {thisJob.toolSetNormalized,
                                                  otherJob.toolSetNormalized};

                    // Same toolset: the pair becomes one operation lasting p0 + p1.
                    // Different toolset: op 1 stays a separate operation with its own
                    // time, so op 0 keeps p0 (KTNS uses processingTimes only to check
                    // that the whole pair fits the horizon before starting op 0).
                    if(diferent_toolset_mode == 0) {
                        thisJob.processingTime += otherJob.processingTime;
                        thisJob.isGrouped = true;
                        indicesToDelete.push_back(j);
                    }
                }
            }
            groupedJobs.push_back(thisJob);
        }
    }

    std::sort(indicesToDelete.rbegin(), indicesToDelete.rend());
    for (int index : indicesToDelete) {
        originalJobs.erase(originalJobs.begin() + index);
    }

    for (size_t i = 0; i < originalJobs.size(); ++i) {
        int indexJob = originalJobs[i].indexJob;
        int indexOperation = originalJobs[i].indexOperation;
        std::tuple<int, int> jobKey = std::make_tuple(indexJob, indexOperation);
        mapJobsToOriginalIndex[jobKey] = i;
    }

    // numberJobs = originalJobs.size();
    numberJobs = groupedJobs.size();

}

// ------------------------------------------------------------------------------------------------------------------------------------------------------
// LOAD BEEZAO
// ------------------------------------------------------------------------------------------------------------------------------------------------------

double getMakespan(const std::string& instanceNamePath){
    auto pos1 = instanceNamePath.find_last_of('/');
    std::string instanceName = (pos1 != std::string::npos) ? instanceNamePath.substr(pos1 + 1) : instanceNamePath;

    std::ifstream file("./input/BeezaoRaw/alns-original.csv");
    if (!file.is_open()) {
        throw std::runtime_error("Could not open CSV file");
    }

    std::string line;
    double sum = 0.0;
    int count = 0;

    std::getline(file, line);

    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string field;

        std::getline(ss, field, ',');

        auto pos = field.find('/');
        std::string cleanInstance =
            (pos != std::string::npos) ? field.substr(pos + 1) : field;

        if (cleanInstance != instanceName)
            continue;

        // Column layout of alns-original.csv (see its header row):
        // Instance,makespan,Running time,Final temperature,improvements,iterations,
        // Timeofjobsprocessing,timetoolswitches,solutionsaccepted
        // We want Timeofjobsprocessing: its mean over the 10 ALNS runs of an
        // instance is exactly the delta* of Table D.1 in Dang et al. (2023), the
        // scheduling horizon their Appendix D sets for the Beezao instances
        // ("the makespan obtained by Beezao et al. excluding the idle time caused
        // by tool switches"). makespan itself includes the tool switching time.
        for (int i = 0; i < 5; ++i)
            std::getline(ss, field, ',');   // makespan .. iterations
        std::getline(ss, field, ',');       // Timeofjobsprocessing
        sum += std::stod(field);
        count++;
    }

    if (count == 0) {
        throw std::runtime_error("Instance not found in CSV");
    }

    return sum / count;
}

int SSP::loadInstanceBeezao(string filename) {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error opening Beezao instance file!" << endl;
        exit(1);
    }

    // ---------------------------------------------------------------------
    // Row 1: #machines, #jobs, #tools, capacity of magazine
    int machines, jobs, tools, capacity;
    file >> machines >> jobs >> tools >> capacity;

    numberMachines   = machines;
    numberJobs       = jobs;
    numberJobsUngrouped = jobs;
    numberToolsReal  = tools;
    capacityMagazine = capacity;

    // ---------------------------------------------------------------------
    // Row 2: switching time
    int switchingTime;
    file >> switchingTime;

    // ---------------------------------------------------------------------
    // Row 3: processing times
    vector<int> processingTimes(jobs);
    for (int j = 0; j < jobs; j++) {
        file >> processingTimes[j];
    }

    // ---------------------------------------------------------------------
    // Remaining rows: tool requirement matrix (tools × jobs)
    vector<vector<int>> toolMatrix(tools, vector<int>(jobs, 0));
    for (int t = 0; t < tools; t++) {
        for (int j = 0; j < jobs; j++) {
            file >> toolMatrix[t][j];
        }
    }


    // ---------------------------------------------------------------------
    // Create ToolSets: ONE toolset per job
    originalToolSets.clear();
    for (int j = 0; j < jobs; j++) {
        ToolSet ts;
        ts.indexToolSet = j;
        for (int t = 0; t < tools; t++) {
            if (toolMatrix[t][j] == 1) {
                ts.tools.push_back(t);
            }
        }
        originalToolSets[j] = ts;
    }

    // ---------------------------------------------------------------------
    // Create Jobs
    originalJobs.clear();
    numberOfPriorityJobs = 0;

    for (int j = 0; j < jobs; j++) {
        Job job;
        job.indexJob        = j;
        job.indexOperation = 0;
        job.indexToolSet   = j;
        job.processingTime = processingTimes[j];
        job.priority       = 1;   // default priority
        numberOfPriorityJobs += job.priority;

        job.toolSet        = originalToolSets[j];
        job.toolSetNormalized = originalToolSets[j];
        job.isGrouped      = false;
        job.isReentrant    = false;
        job.flag           = false;

        originalJobs.push_back(job);
    }

    // ---------------------------------------------------------------------
    // Build tool-job boolean matrix
    numberTools = tools;
    toolJob.clear();
    toolJob.resize(numberTools, vector<bool>(numberJobs, false));

    for (int j = 0; j < jobs; j++) {
        for (int t : originalToolSets[j].tools) {
            toolJob[t][j] = true;
        }
    }

    // ---------------------------------------------------------------------
    // The .PMTC format carries no horizon and no unsupervised period. Dang et al.
    // (2023), Appendix D, set the horizon of these instances to delta*, the time
    // Beezao et al.'s ALNS needs to finish every job without tool switching time,
    // and use no unsupervised hours (rho_U = 0, so unsupervisedStart = DAY here).
    // getMakespan() returns that delta* in minutes.
    horizonMinutes = (int)getMakespan(filename);
    unsupervisedStart = DAY;

    file.close();

    return 0;
}

// ------------------------------------------------------------------------------------------------------------------------------------------------------
// LOAD SSP
//
// The repo's single instance format (see input/README.md and
// scripts/instances/convertInstances.py). It replaced three formats that held the same
// information with different field orders: BaseInstances' "cap maq dias nsup" + comma
// tool lists, the legacy ".csv + .dat + shared ToolSetInt.csv", and Consolidated's
// per-row dense bit vector.
//
// It follows the IPMTC-II layout of Beezao et al. (loadInstanceBeezao, same repo under
// input/BeezaoRaw): scalars on one line, one line per vector, then a dense 0/1
// tool x operation matrix. What IPMTC-II has no field for -- priority, the reentrant
// pair, the horizon and the unsupervised shift -- is an extra vector or scalar here.
//
//   line 1   instance name
//   line 2   machines operations tools capacity days unsupervisedMinuts
//   line 3   blank
//   line 4   processing time of each operation
//   line 5   priority of each operation (0/1)
//   line 6   job of each operation
//   line 7   operation index within the job (0, or 1 for the reentrant one)
//   line 8   the toolset id of each operation
//   line 9   the REAL tool id of each matrix row
//   line 10  blank
//   line 11+ the matrix: one row per tool, one column per operation, 1 = required
//
// Line 9 is one addition IPMTC-II does not need: there a tool IS its row index, while
// here the report prints the magazine in real ids (writeJobDetails in evaluateUteis.cpp,
// which walks numberToolsReal), so the file has to say which real id each row is. Rows
// come in first-appearance order, which is the order this loader's normalization would
// assign anyway, so a row index and its normalized index coincide.
//
// Line 8 is the other: the matrix says WHICH tools an operation needs but not that two
// operations need the SAME set, and the solver uses that -- practitioner.cpp groups jobs
// into families by toolset id. The legacy CSV took the id from the shared ToolSetInt.csv
// and the reconstructed instances gave every operation its own, so loading it from the
// file keeps both behaviours instead of inventing (or losing) a grouping.
// ------------------------------------------------------------------------------------------------------------------------------------------------------

int SSP::loadInstanceSSP(string filename) {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error opening instance file " << filename << "!" << endl;
        exit(1);
    }

    string name;
    getline(file, name);                                  // line 1: informational

    int machines, operations, tools, capacity, days, unsupervisedMinuts;
    file >> machines >> operations >> tools >> capacity >> days >> unsupervisedMinuts;
    if (!file || operations <= 0 || tools <= 0) {
        cerr << "Malformed header in instance file " << filename << "!" << endl;
        exit(1);
    }
    capacityMagazine  = capacity;
    numberMachines    = machines;
    horizonMinutes    = days * DAY;
    unsupervisedStart = unsupervisedMinuts;

    vector<int> processingTime(operations), priority(operations);
    vector<int> jobOf(operations), operationOf(operations), toolSetOf(operations);
    vector<int> realTool(tools);
    for (auto &v : {&processingTime, &priority, &jobOf, &operationOf, &toolSetOf})
        for (int i = 0; i < operations; i++) file >> (*v)[i];
    for (int t = 0; t < tools; t++) file >> realTool[t];
    if (!file) {
        cerr << "Truncated vectors in instance file " << filename << "!" << endl;
        exit(1);
    }

    // ---------------------------------------------------------------------
    // One Job per operation, in file order, keeping the toolset id the file gives.
    originalJobs.clear();
    originalToolSets.clear();
    ferramentas.clear();
    ferramentNormalizadaXFerramentaReal.clear();
    normalizedToolSets.clear();
    numberOfPriorityJobs = 0;

    for (int i = 0; i < operations; i++) {
        Job tmpJob;
        tmpJob.indexJob        = jobOf[i];
        tmpJob.indexOperation  = operationOf[i];
        tmpJob.processingTime  = processingTime[i];
        tmpJob.priority        = priority[i];
        tmpJob.indexToolSet    = toolSetOf[i];
        tmpJob.isGrouped       = false;
        tmpJob.isReentrant     = false;
        tmpJob.flag            = false;
        numberOfPriorityJobs  += tmpJob.priority;
        originalJobs.push_back(tmpJob);
    }

    // The matrix arrives tool by tool, so the toolsets are filled column-wise.
    for (int t = 0; t < tools; t++) {
        for (int i = 0; i < operations; i++) {
            int bit;
            if (!(file >> bit)) {
                cerr << "Truncated matrix in instance file " << filename
                     << " (tool " << t << ", operation " << i << ")!" << endl;
                exit(1);
            }
            if (bit) originalJobs[i].toolSet.tools.push_back(realTool[t]);
        }
    }
    file.close();

    // Operations that share a toolset id carry the same tool list, so writing the
    // entry once per operation leaves one entry per DISTINCT toolset, which is what
    // the removed legacy-CSV loader built from the shared ToolSetInt.csv ids.
    for (int i = 0; i < operations; i++) {
        originalJobs[i].toolSet.indexToolSet = toolSetOf[i];
        originalToolSets[toolSetOf[i]] = originalJobs[i].toolSet;
    }

    // ---------------------------------------------------------------------
    // Mark reentrant jobs (operation 1 -> find matching operation 0)
    for (auto &thisJob : originalJobs) {
        if (thisJob.indexOperation == 1) {
            for (auto &otherJob : originalJobs) {
                if (otherJob.indexOperation == 0 && otherJob.indexJob == thisJob.indexJob) {
                    thisJob.isReentrant  = true;
                    otherJob.isReentrant = true;
                }
            }
        }
    }

    // ---------------------------------------------------------------------
    // Normalization: real tool id -> dense 0-based index, by first appearance.
    int ferramentaIndex = 0;
    for (auto &thisJob : originalJobs) {
        for (auto &tool : thisJob.toolSet.tools) {
            if (ferramentas.find(tool) == ferramentas.end()) {
                ferramentas[tool] = ferramentaIndex;
                ferramentNormalizadaXFerramentaReal[ferramentaIndex] = tool;
                ferramentaIndex++;
            }
        }
    }
    numberOfTools = ferramentaIndex;
    numberTools   = ferramentaIndex;

    numberToolsReal = 0;
    for (const auto &[key, value] : originalToolSets) {
        for (const auto &tool : value.tools) {
            if (tool > numberToolsReal) numberToolsReal = tool;
        }
    }
    numberToolsReal++;

    for (auto &thisJob : originalJobs) {
        ToolSet tmpToolSet;
        tmpToolSet.indexToolSet = thisJob.indexToolSet;
        for (auto &tool : thisJob.toolSet.tools) {
            tmpToolSet.tools.push_back(ferramentas[tool]);
        }
        normalizedToolSets[thisJob.indexToolSet] = tmpToolSet;
        thisJob.toolSetNormalized = normalizedToolSets[thisJob.indexToolSet];
    }

    numberJobsUngrouped = originalJobs.size();
    numberJobs          = originalJobs.size();

    // ---------------------------------------------------------------------
    // Tool-job boolean matrix, indexed by normalized tool and by JOB id (not by
    // position): the two operations of a reentrant pair share a column, so the
    // column is their union, exactly as every previous loader built it.
    toolJob.assign(numberTools, vector<bool>(numberJobs, false));
    for (auto &thisJob : originalJobs) {
        for (auto &tool : thisJob.toolSetNormalized.tools) {
            toolJob[tool][thisJob.indexJob] = true;
        }
    }

    return 0;
}


// ------------------------------------------------------------------------------------------------------------------------------------------------------
// LOAD PRINTS
// ------------------------------------------------------------------------------------------------------------------------------------------------------

void SSP::printDataReport() {
#ifdef FMT
    fmt::print("\n------------------------------------------------------------------------------------------------------------------------------------------\n");
    fmt::print("DATA REPORT\n");
    fmt::print("------------------------------------------------------------------------------------------------------------------------------------------\n\n");

    fmt::print("Number of Machines: {}\n", numberMachines);
    fmt::print("Capacity of Magazine: {}\n", capacityMagazine);
    fmt::print("Horizon (minutes): {}\n", horizonMinutes);
    fmt::print("Unsupervised starts at minute: {}\n\n", unsupervisedStart);
    fmt::print("Number of Tools: {}\n\n", numberTools);
    fmt::print("Number of Original Jobs: {}\n\n", numberJobs);

    fmt::print("\n------------------------------------------------------------------------------------------------------------------------------------------\n");
    fmt::print("JOBS DATA\n");
    fmt::print("------------------------------------------------------------------------------------------------------------------------------------------\n\n");

    size_t index = 0;
    for (const auto &thisJob : originalJobs) {
        fmt::print("Index: {}\n", index);
        fmt::print("Job: {}\n", thisJob.indexJob);
        fmt::print("Operation: {}\n", thisJob.indexOperation);
        fmt::print("ProcessingTime: {}\n", thisJob.processingTime);
        fmt::print("Priority: {}\n", thisJob.priority);
        fmt::print("ToolSet Tools: {}\n", fmt::join(thisJob.toolSet.tools, " "));
        fmt::print("thisJob.indexToolSet: {}\n", thisJob.indexToolSet);
        fmt::print("thisJob.toolSet.indexToolSet: {}\n", thisJob.toolSet.indexToolSet);
        fmt::print("Normalized ToolSet Tools: {}\n", fmt::join(normalizedToolSets[thisJob.indexToolSet].tools, " "));
        fmt::print("isGrouped: {}\n", thisJob.isGrouped);
        fmt::print("ProcessingTimes: {}\n\n", fmt::join(thisJob.processingTimes, " "));
        ++index;
    }

    fmt::print("------------------------------------------------------------------------------------------------------------------------------------------\n");
    fmt::print("TOOL SET\n");
    fmt::print("------------------------------------------------------------------------------------------------------------------------------------------\n\n");

    // print the tool set map
    for (const auto &[key, value] : originalToolSets) {
        fmt::print("ToolSet: {}\n", key);
        fmt::print("Tools: {}\n\n", fmt::join(value.tools, " "));
    }

    fmt::print("------------------------------------------------------------------------------------------------------------------------------------------\n");
    fmt::print("TOOL NORMALIZED\n");
    fmt::print("------------------------------------------------------------------------------------------------------------------------------------------\n\n");

    // print the tool set map
    for (const auto &[key, value] : normalizedToolSets) {
        fmt::print("ToolSet: {}\n", key);
        fmt::print("Tools: {}\n\n", fmt::join(value.tools, " "));
    }

    fmt::print("------------------------------------------------------------------------------------------------------------------------------------------\n");
    fmt::print("TOOL JOB\n");
    fmt::print("------------------------------------------------------------------------------------------------------------------------------------------\n\n");

    // print the toolJob matrix
    for (int i = 0; i < numberTools; i++) {
        fmt::print("Tool: {}\n", i);
        fmt::print("Jobs: {}\n\n", fmt::join(toolJob[i], " "));
    }

#endif
}

