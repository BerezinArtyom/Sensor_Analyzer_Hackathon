#pragma once
#include <fstream>
#include <random>
static uint8_t memoryPool[8 * 1024 * 1024];
static size_t poolPtr = 0;
const int channels = 20;//23
const int windowSize = 15;
template<typename T>
T* allocateStatic(size_t s) 
{
    T* res = reinterpret_cast<T*>(&memoryPool[poolPtr]);
    poolPtr += s * sizeof(T);
    return res;
}
constexpr float border = 10;
inline float Relu(float f) 
{
   // return f / 10.f;
    /*
    if (f > 0)
        return f;
    else
     //   return -0.1f;
        return 0.1f;
        //*/
    return 1.0f / (1.0f + std::exp(-f));
    /*
    if (f > border)
        return 1;
    if(f < -border)
        return 0;
    return (f / border) + 0.5f;
    //*/
  //  return f / (1 + abs(f));
}
inline float ReluDerivative(float f)
{
  //  return f / 10.f;
    /*
    if (f > 0)
        return 1;
    else
       // return -0.1;
        return 0.1f;
        //*/
  //   f = Relu(f);
    return f * (1.0f - f);
  //  return f * (1.0f - f);
    /*
    if (f < 1 && f > 0)
        return 1 / border;
    else
        return 0.1f;
    //*/
  //  return pow(1 / (1 + abs(f)),2);
}
inline static std::mt19937 engine = std::mt19937(time(0));
inline float Random(float min, float max)
{
   std::uniform_real_distribution<float> dist(min, max);
   return dist(engine);
}
struct Layer
{
    float* weights;
    float* biases;
    float* vals;
    float* rawvals;
    float* deltaVals;
    int sizeHere;
    int sizePrev;
    float* prevVals;
    void Init(int sizePrev0, int sizeHere0, float* sourceValues)
    {
        prevVals = sourceValues;
        sizeHere = sizeHere0;
        sizePrev = sizePrev0;
        weights = allocateStatic<float>(sizePrev * sizeHere);
        biases = allocateStatic<float>(sizeHere);
        vals = allocateStatic<float>(sizeHere);
      //  vals = allocateStatic<float>(sizeHere * 2);
        deltaVals = allocateStatic<float>(sizeHere);
        for (int i = 0; i < sizeHere; i++)
            for (int j = 0; j < sizePrev; j++)
              //  weights[(i * sizePrev) + j] = Random(0.1f,1);
                weights[(i * sizePrev) + j] = Random(-1,1);
        for (int i = 0; i < sizeHere; i++)
          //  biases[i] = Random(-1,1);
            biases[i] = Random(-1,1);
    }
    void Forward()
    {
        for (int i = 0; i < sizeHere; i++)
            vals[i] = 0;
        for (int i = 0; i < sizeHere; i++)
        {
            for (int j = 0; j < sizePrev; j++)
                vals[i] += prevVals[j] * weights[(i * sizePrev) + j];
            vals[i] += biases[i];
            vals[i] = Relu(vals[i]);
        }
    }
    void CreateGradient(float* gradLower)
    {
        for (int i = 0; i < sizePrev; i++)
            gradLower[i] = 0;
        for (int j = 0; j < sizePrev; j++)
        {
            for (int i = 0; i < sizeHere; i++)
            {
                gradLower[j] += deltaVals[i] * weights[(i * sizePrev) + j];
            }
            gradLower[j] *= ReluDerivative(prevVals[j]);
        }
    }
    void ApplyCorrections(float rate)
    {
        for (int i = 0; i < sizePrev; i++)
        {
            for (int j = 0; j < sizeHere; j++)
            {
                weights[(j * sizePrev) + i] += deltaVals[j] * prevVals[i] * rate;
            }
            biases[i] += deltaVals[i] * rate;
        }
        for (int i = 0; i < sizeHere; i++)
            biases[i] += deltaVals[i] * rate;
    }
    void ShowWeightsAndBiases()
    {
        for (int i = 0; i < sizePrev; i++)
        {
            for (int j = 0; j < sizeHere; j++)
            {
                std::cout << "Weight" << i << " " << j << ": " << weights[(j * sizePrev) + i] << std::endl;
            }
            std::cout << "Bias" << i << ": " << biases[i] << std::endl;
        }
    }
};

class NeuralNetwork
{
public:
    static const int layernum = 3;
    Layer layers[layernum];
    NeuralNetwork()
    {
        layers[0].Init(windowSize,80,nullptr);
        layers[1].Init(80,60, layers[0].vals);
        layers[2].Init(60,1, layers[1].vals);

        /*
        layers[0].Init(2,15,nullptr);
        layers[1].Init(15,1, layers[0].vals);
        //*/
    }
    void Save()
    {
        std::string name = "weights.bin";
        std::ofstream File(name, std::ios::binary);
        if (File.is_open())
        {
            File.write(reinterpret_cast<const char*>(memoryPool), poolPtr);
            File.close();
        }
    }
    int Load()
    {
        std::string name = "weights.bin";
        std::ifstream File(name, std::ios::binary);
        if (File.is_open())
        {
            File.seekg(0, std::ios::end);
            int len = File.tellg();
            File.seekg(0, std::ios::beg);

            File.read(reinterpret_cast<char*>(memoryPool), len);

            File.close();
            return 0;
        }
        else
            return 1;
    }
    void ShowWeightsAndBiases()
    {
        for (int i = 0; i < layernum; i++)
        {
            layers[i].ShowWeightsAndBiases();
        }
    }
    float* Forward(float* vals)
    {
        layers[0].prevVals = vals;
        for (int i = 0; i < layernum; i++)
        {
            layers[i].Forward();
        }
        return layers[layernum - 1].vals;
    }
    float Backward(float* inputVals, float* targetRez, float rate)
    {
        Forward(inputVals);
        float sum = 0;
        for (int i = 0; i < layers[layernum - 1].sizeHere; i++)
        {
            layers[layernum - 1].deltaVals[i] = (targetRez[i] - layers[layernum - 1].vals[i]) * ReluDerivative(layers[layernum - 1].vals[i]);
            sum += abs(targetRez[i] - layers[layernum - 1].vals[i]);
        }
        sum /= ((float)layers[layernum - 1].sizeHere);
        for (int i = layernum - 1; i > 0; i--)
        {
            layers[i].CreateGradient(layers[i - 1].deltaVals);
        }
        for (int i = layernum - 1; i >= 0; i--)
        {
            layers[i].ApplyCorrections(rate);
        }
        return sum;
    }
};