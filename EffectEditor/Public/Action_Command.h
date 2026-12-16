#pragma once

#include "ICommand.h"

NS_BEGIN(EffectEditor)

// 되돌리기와 다시 하기에 부를 함수 두 개로 만드는 명령
// 변경은 부르는 쪽이 이미 적용했다고 보므로 Execute()는 아무것도 하지 않는다
class Action_Command final : public ICommand
{
public:
    Action_Command(function<void()> onUndo, function<void()> onRedo, string desc = "Action");
    ~Action_Command() override = default;

public:
    void Execute() override;
    void Undo() override;
    void Redo() override;

    string Get_Description() const override { return _desc; }

private:
    function<void()> _onUndo{};
    function<void()> _onRedo{};
    string _desc{};

public:
    static Shared<Action_Command> Create(function<void()> onUndo, function<void()> onRedo, string desc = "Action");
    void Free() override;
};

NS_END
