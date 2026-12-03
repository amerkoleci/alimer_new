// Copyright (c) Amer Koleci and Contributors.
// Licensed under the MIT License (MIT). See LICENSE in the repository root for more information.

#pragma once

#include "Alimer/Core/TypeInfo.h"

namespace Alimer
{
    class Event;

    /// Base class for objects with type identification
    class ALIMER_API Object : public RefCounted
    {
    public:
        /// Constructor.
        Object() = default;
        /// Destructor.
        virtual ~Object() = default;

        /// Return type hash.
        virtual StringId32 GetType() const = 0;
        /// Return type info.
        [[nodiscard]] virtual const TypeInfo* GetTypeInfo() const noexcept { return GetTypeInfoStatic(); }

        /// Return type info static.
        [[nodiscard]] static const TypeInfo* GetTypeInfoStatic() noexcept
        { 
            static const Alimer::TypeInfo typeInfoStatic("Object", nullptr);
            return &typeInfoStatic; 
        }

        /// Check current instance is type of specified type.
        bool IsInstanceOf(StringId32 type) const;
        /// Check current instance is type of specified type.
        bool IsInstanceOf(const TypeInfo* typeInfo) const;
        /// Check current instance is type of specified class.
        template <typename T> bool IsInstanceOf() const { return IsInstanceOf(T::GetTypeInfoStatic()); }
        /// Cast the object to specified most derived class.
        template <typename T> T* Cast() { return IsInstanceOf<T>() ? static_cast<T*>(this) : nullptr; }
        /// Cast the object to specified most derived class.
        template <typename T> const T* Cast() const
        {
            return IsInstanceOf<T>() ? static_cast<const T*>(this) : nullptr;
        }

        /// Return id for referring to the object in serialization.
        [[nodiscard]] virtual uint32 GetId() const { return 0; }
    };
}

#define ALIMER_OBJECT(typeName, baseTypeName) \
public: \
    using Parent = baseTypeName; \
    virtual Alimer::StringId32 GetType() const override { return GetTypeInfoStatic()->GetType(); } \
    virtual const Alimer::TypeInfo* GetTypeInfo() const noexcept override { return GetTypeInfoStatic(); }  \
    static Alimer::StringId32 GetTypeStatic() { return GetTypeInfoStatic()->GetType(); } \
    static const Alimer::TypeInfo* GetTypeInfoStatic() \
    { \
        static const Alimer::TypeInfo typeInfoStatic(#typeName, Parent::GetTypeInfoStatic()); \
        return &typeInfoStatic; \
    }
