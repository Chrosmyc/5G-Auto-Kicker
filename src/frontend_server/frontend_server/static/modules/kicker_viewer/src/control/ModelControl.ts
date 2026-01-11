import { URDFRobot } from "urdf-loader";
import {  TeamName } from "../global/types/urdf";
import { Team } from "./Team";
import { TEAM_NAMES } from "../global/constants/urdf";



type TeamsDict = {
    [k in TeamName]: Team
}

export class ModelControl {


    private _teams : TeamsDict
    get teams() {
        return this._teams
    }

    constructor(model: URDFRobot) {

        this._teams = {} as TeamsDict
        TEAM_NAMES.forEach(teamName => this._teams[teamName] = new Team(teamName,model))
    }
}