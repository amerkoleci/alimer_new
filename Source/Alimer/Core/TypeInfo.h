// Copyright (c) Amer Koleci and Contributors.
// Licensed under the MIT License (MIT). See LICENSE in the repository root for more information.

#pragma once

#include "Alimer/Core/RefCounted.h"
#include "Alimer/Core/StringId.h"
#include <type_traits>

namespace Alimer
{
    class TypeInfoReflection;
    class Object;
    class ObjectFactory;
    template <class T> class ObjectFactoryImpl;

    /// Type info.
    class ALIMER_API TypeInfo final
    {
    public:
        /// Construct.
        TypeInfo(StringView name, const TypeInfo* baseTypeInfo);
        /// Destruct.
        ~TypeInfo() = default;

        void SetName(StringView name) { _name = name; }

        /// Check current type is type of specified type.
        [[nodiscard]] bool IsTypeOf(StringId32 type) const;
        /// Check current type is type of specified type.
        [[nodiscard]] bool IsTypeOf(const TypeInfo* typeInfo) const;
        /// Check current type is type of specified class type.
        template <typename T> [[nodiscard]] bool IsTypeOf() const { return IsTypeOf(T::GetTypeInfoStatic()); }

        /// Return type.
        [[nodiscard]] StringId32 GetType() const { return _type; }
        /// Return type name.
        [[nodiscard]] const String& GetName() const { return _name; }
        /// Return base type info.
        [[nodiscard]] const TypeInfo* GetBaseTypeInfo() const { return _baseTypeInfo; }
        /// Return type info reflection.
        [[nodiscard]] TypeInfoReflection* GetReflection() const { return _reflection; }
        /// Return properties descriptions, or null if none defined.
        //[[nodiscard]] const PropertyVector& GetProperties() const;

    private:
        /// Type.
        StringId32 _type;
        /// Type name.
        String _name;
        /// Base class type info.
        const TypeInfo* _baseTypeInfo;
        /// Reflection
        TypeInfoReflection* _reflection;
    };

    /// Get type info by type hash. Return pointer to it or null if does not exist.
    ALIMER_API const TypeInfo* TypeOf(StringId32 typeId);

    /// Get type info by type hash using generic type. Return pointer to it or null if does not exist.
    template <typename T> static const TypeInfo* TypeOf()
    {
        return T::GetTypeInfoStatic();
    }

    /// Reflection of type info, used for registering properties, serialization and scripting.
    class ALIMER_API TypeInfoReflection final : public RefCounted
    {
    public:
        TypeInfoReflection(const TypeInfo* typeInfo);

        [[nodiscard]] ObjectFactory* GetFactory() const { return _factory.get(); }
        void SetFactory(ObjectFactory* factory);

        /// Register an object factory, template version.
        template <class T> inline void SetFactory()
        {
            SetFactory(new ObjectFactoryImpl<T>());
        }

        [[nodiscard]] const String& GetCategory() const { return _catogory; }
        void SetCategory(StringView value) { _catogory = value; }

        [[nodiscard]] const String& GetDisplayName() const { return _displayName; }
        void SetDisplayName(StringView value) { _displayName = value; }

        [[nodiscard]] const TypeInfo* GetTypeInfo() const { return _typeInfo; }
        [[nodiscard]] const String& GetTypeName() const { return _typeInfo ? _typeInfo->GetName() : kEmptyString; }
        [[nodiscard]] StringId32 GetTypeNameId() const { return _typeInfo ? _typeInfo->GetType() : StringId32::Empty; }

        //bool RegisterProperty(PropertyInfo* property);

        /// Return properties descriptions, or null if none defined.
        //[[nodiscard]] PropertyVector& GetProperties() { return _properties; }

    private:
        const TypeInfo* _typeInfo = nullptr;
        std::unique_ptr<ObjectFactory> _factory = nullptr;
        String _catogory;
        String _displayName;
        //PropertyVector _properties;
    };

    /// Base class for object factories.
    class ALIMER_API ObjectFactory
    {
    public:
        /// Destructor.
        virtual ~ObjectFactory() = default;

        /// /// Create an object.
        virtual RefPtr<Object> CreateObject() = 0;
    };

    /// Template implementation of the object factory.
    template <class T> class ObjectFactoryImpl : public ObjectFactory
    {
    public:
        /// Create an object of the specific type.
        RefPtr<Object> CreateObject() override { return MakeRef<T>(); }
    };

    /// Get type info reflection by type hash. Return pointer to it or null if does not exist.
    ALIMER_API TypeInfoReflection* GetTypeInfoReflection(StringId32 typeId);

    /// Get type info reflection by type info. Return pointer to it or null if does not exist.
    ALIMER_API TypeInfoReflection* GetTypeInfoReflection(const TypeInfo* typeInfo);

    /// Register an object factory.
    ALIMER_API void RegisterFactory(const TypeInfo* typeInfo, ObjectFactory* factory);
    /// Create an object by type hash. Return pointer to it or null if no factory found.
    ALIMER_API RefPtr<Object> CreateObject(const TypeInfo* typeInfo); 
    /// Create an object by type hash. Return pointer to it or null if no factory found.
    ALIMER_API RefPtr<Object> CreateObject(StringId32 type);
}
