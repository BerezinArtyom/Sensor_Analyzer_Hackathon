//#include "pch.h"
#include <fstream>
#include <cstdio>
#include <filesystem>
#include <iostream>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#define MKDIR(path) mkdir(path, 0777)
#endif

// Область значений рассматриваемая для каждого момента времени
const int windowSize = 15;
// Входной файл
const char* inputFile = "input.csv";
// Порог суммарного отклонения после которого выдаётся 0 (отказ).
const float treshold = 0.25f;

char input[1024 * 1024 * 8];
char output[1024 * 1024 * 8];
float buffer[1024 * 1024 * 8];
float resultbuffer[1024 * 1024 * 4];
float nnInputBuffer[windowSize];
int bufferInd = 0;
int rezind = 0;
int channels = 0;
int PrepareFile(const char* path)
{
    channels = 0;
    bufferInd = 0;
    int len = 0;
    std::ifstream File(path, std::ios::binary);
    if (File.is_open())
    {
        File.seekg(0, std::ios::end);
        len = File.tellg();
        File.seekg(0, std::ios::beg);

        File.read(reinterpret_cast<char*>(input), len);

        File.close();
    }
    else
        return -1;
    int i = 0;
    char floatbuf[30];
    int floatbufind = 0;
    // Skip table columns names
    // uint8_t st = 0;
    bool st = 0;
    for (; ; i++)
    {
        if (input[i] == ';')
            channels++;
        if (input[i] == '\n' || input[i] == '\r')
            st = 1;
        else
            if (st == 1)
                break;
        if (i >= len)
            return -2;
    }
    bool timeValue = 1;
    int chanelsnum = 0;
    for (; i < len; i++)
    {
        if (input[i] == '\n' || input[i] == '\r')
        {
            if (floatbufind > 0 && chanelsnum < channels)
            {
                for (int j = 0; j < 10; j++)
                    if (floatbuf[j] == '.')
                        floatbuf[j] = ',';
                buffer[bufferInd] = std::stof(floatbuf);
                bufferInd++;
            }
            for (int j = 0; j < 30; j++)
                floatbuf[j] = 0;
            floatbufind = 0;
            chanelsnum = 0;
            timeValue = 1;
            continue;
        }
        if (input[i] != ';')
        {
            if (!timeValue)
            {
                floatbuf[floatbufind] = input[i];
                floatbufind += 1;
            }
        }
        else
        {
            if (timeValue)
            {
                timeValue = 0;
            }
            else
            {
                if (chanelsnum < channels)
                {
                    for (int j = 0; j < 30; j++)
                        if (floatbuf[j] == '.')
                            floatbuf[j] = ',';
                    buffer[bufferInd] = std::stof(floatbuf);
                    bufferInd++;
                    chanelsnum++;
                }
                for (int j = 0; j < 30; j++)
                    floatbuf[j] = 0;
                floatbufind = 0;
            }
        }
    }
    return 0;
}
void ProcessCurrent()
{
    rezind = 0;
    float maxdelt = 0;
    for (int i = 0; i < bufferInd - (channels * (windowSize + 1)); i++)
    {
        for (int w = 0; w < windowSize; w++)
            nnInputBuffer[w] = buffer[i + (w * channels)] - buffer[i + ((w + 1) * channels)];
        float max = 0;
        for (int w = 0; w < windowSize; w++)
            if (abs(buffer[i + (w * channels)]) > max)
                max = abs(buffer[i + (w * channels)]);
        bool b = 0;
        float sum = 0;
        for (int w = 1; w < windowSize; w++)
            sum += abs(nnInputBuffer[w - 1] - nnInputBuffer[w]);
        sum /= max + 1e-6f;
        resultbuffer[rezind] = sum;
        rezind++;
        /*
        if (sum > maxdelt)
            maxdelt = sum;
        if ((i - 1) % channels == 0)
        {
            resultbuffer[rezind] = maxdelt;
            rezind++;
            maxdelt = 0;
        }
        //*/
    }
}
void SaveResult()
{
    int search = 0;
    int r = 0;
    //input
    for (int i = 0; i < channels; i++)
    {
        r = 0;
        if (i == 22)
        {
            r += 1;
            r -= 1;
        }
        while (input[r] != ';')
        {
            output[r] = input[r];
            r++;
        }
        output[r] = input[r];
        r++;
        search = r;
        int num = 0;
        while (num < i)
        {
            if (input[search] == ';')
                num++;
            search++;
        }
        if(input[search] == ';')
            search++;
        while (input[search] != ';' && input[search] != '\n')
        {
            if (input[search] != '\r')
            {
                output[r] = input[search];
                r++;
            }
            search++;
        }
        output[r] = ';';
        search++;
        r++;

        for (char c : "0 - Bad, 1 - Good\n")
        {
            output[r] = c;
            r++;
        }
        r--;
        char floatconverter[30];
        for (int e = i; e < rezind; e += channels)
        {
            if (i < channels - 1)
            {
                bool b = 0;
                while (1)
                {
                    if (input[search] == '\n' || input[search] == '\r')
                        if (b)
                        {
                            break;
                            b = 0;
                        }
                        else
                            b = 1;
                    search++;
                }
                search++;
            }
            //////////////////////////////
            while (input[search] != ';')
            {
                output[r] = input[search];
                search++;
                r++;
            }
            output[r] = input[search];
            r++;
            search++;
            int num = 0;
            
            while (num < i)
            {
                if (input[search] == ';')
                    num++;
                search++;
            }
            if (input[search] == ';')
                search++;
            while (input[search] != ';' && input[search] != '\n')
            {
                if (input[search] != '\r')
                {
                    output[r] = input[search];
                    r++;
                }
                search++;
            }
            output[r] = ';';
            search++;
            r++;
            if(resultbuffer[e] > treshold)
                output[r] = '0';
            else
                output[r] = '1';
            r++;
            /*
            for (int n = 0; n < 30; n++)
                floatconverter[n] = 0;
            std::to_chars(floatconverter, floatconverter + 30,resultbuffer[e]);
            for (int t = 0; t < 30; t++)
            {
                if (floatconverter[t] == 0)
                    break;
                output[r] = floatconverter[t];
                r++;
            }
            //*/
            output[r] = '\n';
            r++;
        }

        //*
        char fileName[64];
        snprintf(fileName, sizeof(fileName), "result/output%d.csv", i);

        std::ofstream outFile(fileName);
        if (outFile)
        {
            outFile.write(output, r);
            outFile.close();
        }
        //*/
    }
}
int main()
{
    setlocale(0,"ru");
    MKDIR("result");
    if(PrepareFile(inputFile))
        std::cout << "File not found.\n";;
    ProcessCurrent();
    SaveResult();
    std::cout << "Done.\n";
}
