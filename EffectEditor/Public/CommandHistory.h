#pragma once

NS_BEGIN(Engine)
class ICommand;
NS_END

NS_BEGIN(EffectEditor)

// 에디터의 되돌리기 기록. 최대 kMaxHistory개까지 쌓고, 넘치면 가장 오래된 명령부터 버린다
class CommandHistory final
{
public:
    CommandHistory() = default;
    ~CommandHistory() = default;

public:
    void Execute(const Shared<ICommand>& command);
    void Undo();
    void Redo();

    void Clear();

public:
    bool CanUndo() const { return !_undoStack.empty(); }
    bool CanRedo() const { return !_redoStack.empty(); }

private:
    static constexpr size_t kMaxHistory{ 100 };

private:
    vector<Shared<ICommand>> _undoStack{};
    vector<Shared<ICommand>> _redoStack{};

public:
    static Unique<CommandHistory> Create();
};

NS_END
