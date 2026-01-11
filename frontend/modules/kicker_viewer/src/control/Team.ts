import { URDFRobot } from "urdf-loader"
import { RodName, TeamName } from "../global/types/urdf"
import { Player } from "./Player"
import { ROD_NAMES } from "../global/constants/urdf"

type PlayersDict = {
    [k in RodName] : Player
}


export class Team {

    public name : TeamName
    public players : PlayersDict

    constructor(name : TeamName, model : URDFRobot){
        this.name = name
        this.players = {} as PlayersDict
        ROD_NAMES.forEach(rodName => this.players[rodName] = new Player(rodName, this, model))
    }
}