type Player = {
    health: int,
    score: int
}

local function take_damage(p: Player, amount: int): Player
    p.health -= amount
    return p
end

local p: Player = { health = 100, score = 0 }
local i: int = 0

while i < 3 do
    if p.health > 10 then
        p = take_damage(p, 20)
        print(p.health)
    else
        print("Dead")
    end
    i += 1
end

print(p.score)
