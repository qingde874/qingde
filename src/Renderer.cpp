#include "Renderer.h"
#include <vector>
#include <iostream>

Renderer::Renderer(int stageWidth, int stageHeight)
    : stageWidth_(stageWidth)
    , stageHeight_(stageHeight)
    , fullWidth_(true)
    , consoleHandle_(GetStdHandle(STD_OUTPUT_HANDLE))
{
}

void Renderer::Initialize()
{
    COORD bufferSize = { 80, 25 };
    SetConsoleScreenBufferSize(consoleHandle_, bufferSize);

    CONSOLE_CURSOR_INFO cursorInfo = { 1, FALSE };
    SetConsoleCursorInfo(consoleHandle_, &cursorInfo);
}

void Renderer::SetFullWidth(bool fullWidth)
{
    fullWidth_ = fullWidth;
}

void Renderer::Render(const Snake& snake, const Food& food, int score, bool showInfo)
{
    RenderStage(snake, food);
    if (showInfo)
        RenderInfo(score);
}

void Renderer::RenderGameOver()
{
    DrawTextAt(2, 8, L"游戏结束!!");
    DrawTextAt(2, 9, L"Y重新开始/N退出");
}

void Renderer::RenderStage(const Snake& snake, const Food& food)
{
    // 舞台总列数、行数（包含边界厚度 kThickness = 2）
    int stageCols = fullWidth_ ? (stageWidth_ + kThickness * 2) * 2 : (stageWidth_ + kThickness * 2);
    int stageRows = stageHeight_ + kThickness * 2;
    std::vector<CHAR_INFO> buffer(stageCols * stageRows);

    CHAR_INFO blank = {};
    blank.Attributes = 0x0F;
    blank.Char.UnicodeChar = L' ';
    std::fill(buffer.begin(), buffer.end(), blank);

    auto putCell = [&](int x, int y, wchar_t ch, WORD attribute) {
        if (x < 0 || x >= stageCols || y < 0 || y >= stageRows)
            return;
        int index = y * stageCols + x;
        buffer[index].Char.UnicodeChar = ch;
        buffer[index].Attributes = attribute;
    };

    auto putWide = [&](int x, int y, wchar_t ch, WORD attribute) {
        putCell(x, y, ch, attribute);
        putCell(x + 1, y, L' ', attribute);
    };

    if (fullWidth_)
    {
        // ========== 修正：食物和蛇的坐标偏移 ==========
        // 左边界厚度为 kThickness 个宽字符，每个宽字符占2列，所以水平偏移 = 2 * kThickness
        int offsetX = 2 * kThickness;
        int offsetY = kThickness;   // 垂直方向每个边界行占1行

        int fx = offsetX + 2 * food.GetPosition().x;
        int fy = offsetY + food.GetPosition().y;
        putWide(fx, fy, L'★', 0x0C);

        const auto& body = snake.Body();
        for (size_t i = 0; i < body.size(); ++i)
        {
            int sx = offsetX + 2 * body[i].x;
            int sy = offsetY + body[i].y;
            if (i == 0)
                putWide(sx, sy, L'●', 0x09);
            else
                putWide(sx, sy, L'ｏ', 0x0A);
        }

        // ========== 绘制完整边界（厚度 = kThickness）==========
        // 顶部边界：kThickness 行
        for (int thick = 0; thick < kThickness; ++thick)
        {
            for (int i = 0; i < stageCols / 2; ++i)
                putWide(i * 2, thick, L'□', 0x06);
        }

        // 底部边界：kThickness 行
        for (int thick = 0; thick < kThickness; ++thick)
        {
            for (int i = 0; i < stageCols / 2; ++i)
                putWide(i * 2, stageRows - 1 - thick, L'□', 0x06);
        }

        // 左边界：kThickness 列（每个列是一个宽字符）
        for (int thick = 0; thick < kThickness; ++thick)
        {
            for (int row = 0; row < stageHeight_; ++row)
                putWide(thick * 2, kThickness + row, L'□', 0x06);
        }

        // 右边界：kThickness 列
        for (int thick = 0; thick < kThickness; ++thick)
        {
            for (int row = 0; row < stageHeight_; ++row)
                putWide(stageCols - 2 - thick * 2, kThickness + row, L'□', 0x06);
        }
    }
    else
    {
        // 半宽模式：边界厚度为 kThickness 个单字符
        int offsetX = kThickness;
        int offsetY = kThickness;

        int fx = offsetX + food.GetPosition().x;
        int fy = offsetY + food.GetPosition().y;
        putCell(fx, fy, L'F', 0x0C);

        const auto& body = snake.Body();
        for (size_t i = 0; i < body.size(); ++i)
        {
            int sx = offsetX + body[i].x;
            int sy = offsetY + body[i].y;
            if (i == 0)
                putCell(sx, sy, L'O', 0x09);
            else
                putCell(sx, sy, L'o', 0x0A);
        }

        // 顶部边界
        for (int thick = 0; thick < kThickness; ++thick)
        {
            for (int i = 0; i < stageCols; ++i)
                putCell(i, thick, L'#', 0x06);
        }

        // 底部边界
        for (int thick = 0; thick < kThickness; ++thick)
        {
            for (int i = 0; i < stageCols; ++i)
                putCell(i, stageRows - 1 - thick, L'#', 0x06);
        }

        // 左边界
        for (int thick = 0; thick < kThickness; ++thick)
        {
            for (int row = 0; row < stageHeight_; ++row)
                putCell(thick, kThickness + row, L'#', 0x06);
        }

        // 右边界
        for (int thick = 0; thick < kThickness; ++thick)
        {
            for (int row = 0; row < stageHeight_; ++row)
                putCell(stageCols - 1 - thick, kThickness + row, L'#', 0x06);
        }
    }

    COORD bufferSize = { (SHORT)stageCols, (SHORT)stageRows };
    COORD bufferCoord = { 0, 0 };
    SMALL_RECT writeRegion = { 0, 0, (SHORT)(stageCols - 1), (SHORT)(stageRows - 1) };
    WriteConsoleOutputW(consoleHandle_, buffer.data(), bufferSize, bufferCoord, &writeRegion);
}

void Renderer::RenderInfo(int score)
{
    int offsetX = stageWidth_ + kThickness * 2 + 1;
    DrawTextAt(offsetX, 0, L"■ 游戏说明：");
    DrawTextAt(offsetX, 1, L"    A.蛇身自撞，游戏结束");
    DrawTextAt(offsetX, 2, L"    B.蛇可穿墙");
    DrawTextAt(offsetX, 4, L"■ 操作说明：");
    DrawTextAt(offsetX, 5, L"    □ 舞台切换：回车键");
    DrawTextAt(offsetX, 6, L"    □ 向左移动：←A");
    DrawTextAt(offsetX, 7, L"    □ 向右移动：→D");
    DrawTextAt(offsetX, 8, L"    □ 向下移动：↓S");
    DrawTextAt(offsetX, 9, L"    □ 向上移动：↑W");
    DrawTextAt(offsetX, 10, L"    □ 开始游戏：任意方向键");
    DrawTextAt(offsetX, 11, L"    □ 暂停游戏：Space键");
    DrawTextAt(offsetX, 12, L"    □ 退出游戏：x键退出");
    DrawTextAt(offsetX, 13, L"    □ 保存游戏：Z键");
    DrawTextAt(offsetX, 14, L"    □ 加载游戏：C键");
    DrawTextAt(offsetX, 16, L"■ 作者：杭电数媒 李仕");
    DrawTextAt(offsetX, 18, L"● 当前积分: ");
    DrawTextAt(offsetX + 10, 18, std::to_wstring(score));
}

void Renderer::DrawTextAt(int x, int y, const std::wstring& text)
{
    COORD pos;
    if (fullWidth_)
        pos.X = kCornerX + 2 * x + kThickness;
    else
        pos.X = kCornerX + x + kThickness;
    pos.Y = kCornerY + y + kThickness;

    DWORD written = 0;
    WriteConsoleOutputCharacterW(consoleHandle_, text.c_str(), (DWORD)text.size(), pos, &written);

    std::vector<WORD> attrs(text.size(), 0x0F);
    WriteConsoleOutputAttribute(consoleHandle_, attrs.data(), (DWORD)attrs.size(), pos, &written);
}