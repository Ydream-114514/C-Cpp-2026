#pragma once
#include "game.h"
#include "ui.h"

// 场景基类：update() 返回下一个场景（返回 this 表示留在当前场景，
// 返回新分配的对象表示切换，所有权交给 App）
class Scene{
public:
    virtual ~Scene() = default;
    virtual Scene* update() = 0;
    virtual void draw() = 0;
};

// 应用层：负责窗口生命周期与场景切换
class App{
public:
    void run();
private:
    unique_ptr<Scene> scene_;
};
