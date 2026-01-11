import { URDFJoint, URDFRobot } from "urdf-loader";
import { RodName } from "../global/types/urdf";
import { Team } from "./Team";
import { degToRad } from "three/src/math/MathUtils.js";
import { JOINT_TYPES } from "../global/constants/urdf";

type JointsDict = {
    translationJoint: URDFJoint,
    rotationJoint: URDFJoint
}


export class Player {

    public name: string
    public team: Team

    private joints: JointsDict

    constructor(name: RodName, team: Team, model: URDFRobot) {
        this.team = team
        this.name = name


        this.joints = {} as JointsDict
        JOINT_TYPES.forEach(jointType => {
            const movement: keyof JointsDict = jointType === 'Joint1' ? 'rotationJoint' : 'translationJoint'
            this.joints[movement] = model.joints[`${jointType}_${this.name}_${team.name}`]
        })

        this.joints.translationJoint.ignoreLimits = new Boolean(false)
        this.joints.rotationJoint.ignoreLimits = new Boolean(true)
    }

    rotateBy(angle: number) {
        this.joints.rotationJoint.rotation.y += degToRad(angle)
    }

    translateBy(meter: number) {
        this.joints.translationJoint.position.y += meter
    }

    rotateTo(angle: number) {
        this.joints.rotationJoint.rotation.y = degToRad(angle)
    }
    translateTo(xPos: number) {
        this.joints.translationJoint.position.y = xPos
    }

    moveTo(xPos: number, angle: number) {
        this.rotateTo(angle)
        this.translateTo(xPos)
    }

}