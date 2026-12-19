#ifndef PROJECT_BRUTALITY_MINIMAL_BASES_H
#define PROJECT_BRUTALITY_MINIMAL_BASES_H

#ifdef _WIN32
#pragma once
#endif

//=============================================================================
// Минимальные типы для Project Brutality (без зависимости от полного SDK)
//=============================================================================

typedef unsigned int uint;
typedef unsigned char byte;
typedef float vec_t;

// Векторные типы (упрощённые)
struct Vector
{
    vec_t x, y, z;
    Vector() : x(0), y(0), z(0) {}
    Vector(vec_t X, vec_t Y, vec_t Z) : x(X), y(Y), z(Z) {}
};

struct QAngle
{
    vec_t x, y, z;
    QAngle() : x(0), y(0), z(0) {}
    QAngle(vec_t X, vec_t Y, vec_t Z) : x(X), y(Y), z(Z) {}
};

// Упрощённый указатель на сущность
typedef unsigned int EHANDLE;

// CBaseEntity stub
class CBaseEntity
{
public:
    virtual ~CBaseEntity() {}
    virtual void SetAbsOrigin(const Vector &origin) {}
    virtual Vector GetAbsOrigin() const { return Vector(); }
    virtual void SetAbsAngles(const QAngle &angles) {}
};

// CBasePlayer stub
class CBasePlayer : public CBaseEntity
{
public:
    virtual void TakeDamage(float damage) {}
};

#endif // PROJECT_BRUTALITY_MINIMAL_BASES_H
