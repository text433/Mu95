// Singleton.h - base of the client's single-instance classes.
//
// In the binary each Singleton<T> has its own vtable and a static pointer. For CSQuest:
// vtable 0x0054D4B8, pointer 0x0057EFDC; constructor and destructor appear embedded at
// 0x00403E90 and 0x00403EE0.
#pragma once

template <typename T>
class Singleton
{
    static T* _Singleton;

public:
    Singleton(void)
    {
        if (_Singleton == 0)
        {
            int offset = (int)(T*)1 - (int)(Singleton <T>*)(T*)1;
            _Singleton = (T*)((int)this + offset);
        }
    }

    virtual ~Singleton(void) { _Singleton = 0; }

    static T&   GetSingleton(void)      { return (*_Singleton); }
    static T*   GetSingletonPtr(void)   { return (_Singleton); }
};

template <typename T> T* Singleton <T>::_Singleton = 0;
