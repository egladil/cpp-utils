#include "sqwrap/slot_object.h"

#include "sqwrap.h"

sqwrap::detail::SlotObjectIterator::SlotObjectIterator(const std::shared_ptr<Vm>& vm, const HSQOBJECT& object)
    : vm(vm) {
    if (vm == nullptr) {
        return;
    }

    ScopedVm::invoke(vm, [&]() { this->object = object; });
    advance();
}

sqwrap::detail::SlotObjectIterator::~SlotObjectIterator() {
    if (vm == nullptr) {
        return;
    }

    ScopedVm::invoke(vm, [&]() {
        object = Object();
        iterator = Object();
        pair = {};
    });
}

sqwrap::SlotObject::SlotObject(const std::shared_ptr<Vm>& vm, const HSQOBJECT& object) : vm(vm), object(object) {
    init(*vm);
}

sqwrap::SlotObject::SlotObject(const std::shared_ptr<Vm>& vm, HSQOBJECT&& object) : vm(vm), object(std::move(object)) {
    init(*vm);
}

sqwrap::SlotObject::SlotObject(const SlotObject& other) : vm(other.vm), object(other.object) {
    if (!isNull()) {
        std::shared_ptr vmPtr = vm.lock();
        if (vmPtr == nullptr) {
            return;
        }

        init(*vmPtr);
    }
}

sqwrap::SlotObject::SlotObject(SlotObject&& other) : vm(std::move(other.vm)), object(std::move(other.object)) {
    other.object = NullObject;
    // No init
}

sqwrap::SlotObject::~SlotObject() {
    if (!isNull()) {
        std::shared_ptr<Vm> vmPtr = vm.lock();
        if (vmPtr == nullptr) {
            return;
        }

        ScopedVm::invoke(vm, [&]() { sq_release(ScopedVm::get(), &object); });
    }
}

void sqwrap::SlotObject::init(Vm& vm) {
    if (!isNull()) {
        ScopedVm::invoke(vm, [&]() { sq_addref(ScopedVm::get(), &object); });
    }
}

sqwrap::SlotObject& sqwrap::SlotObject::operator=(const SlotObject& other) {
    this->~SlotObject();
    return *new (this) SlotObject(other);
}

sqwrap::SlotObject& sqwrap::SlotObject::operator=(SlotObject&& other) {
    this->~SlotObject();
    return *new (this) SlotObject(std::move(other));
}
