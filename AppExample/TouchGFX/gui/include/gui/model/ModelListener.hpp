#ifndef MODELLISTENER_HPP
#define MODELLISTENER_HPP

#include <stdint.h>
#include <gui/model/Model.hpp>

class ModelListener
{
public:
    ModelListener() : model(0) {}

    virtual ~ModelListener() {}

    void bind(Model* m)
    {
        model = m;
    }

    /** Notificacao do Model quando ha novas leituras dos 8 sensores. */
    virtual void temperaturesUpdated(const int16_t* /*temps*/) {}

protected:
    Model* model;
};

#endif // MODELLISTENER_HPP
