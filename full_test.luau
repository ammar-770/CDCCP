type Player = { 
    health: int, 
    score: int 
} 
 
local function take_damage(p: Player, amount: int): Player 
    p.health -= amount 
    return p 
end 
 
local p: Player = { health = 100, score = 0 } 
 
    if p.health  then 
        p = take_damage(p, 20) 
        print(p.health) 
    else 
        print(" "Dead) ;
    end ;
    i +=  ;
end ;
 ;
print(p.score)
