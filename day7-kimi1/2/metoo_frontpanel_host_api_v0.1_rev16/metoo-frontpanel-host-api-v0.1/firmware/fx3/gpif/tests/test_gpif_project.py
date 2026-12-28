#!/usr/bin/env python3
"""Structural checks for the editable metoo GPIF II Designer project.

These tests do not run GPIF II Designer and do not validate generated register
settings, timing, FPGA pins, or physical hardware behavior.
"""

from pathlib import Path
import re
import unittest
import xml.etree.ElementTree as ET


GPIF_DIR = Path(__file__).resolve().parents[1]
PROJECT_DIR = GPIF_DIR / "metoo_gpif.cydsn"
MODEL_PATH = PROJECT_DIR / "projectfiles" / "gpif2model.xml"
VIEW_PATH = PROJECT_DIR / "projectfiles" / "gpif2view.xml"
TIMING_PATH = PROJECT_DIR / "projectfiles" / "gpif2timingsimulation.xml"
FX3_DIR = Path(__file__).resolve().parents[2]


def xml_root(path):
    return ET.parse(path).getroot()


def signal_map(root):
    return {
        signal.attrib["ElementId"]: signal
        for signal in root.findall("./Signals/Signal")
    }


def named(element, tag):
    value = element.findtext(tag)
    if value is None:
        raise AssertionError(f"Missing {tag} in {element.attrib}")
    return value


class GpifProjectTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.model = xml_root(MODEL_PATH)
        cls.view = xml_root(VIEW_PATH)
        cls.timing = xml_root(TIMING_PATH)
        cls.states = {
            state.attrib["ElementId"]: state
            for state in cls.model.findall("./StateMachine/State")
        }
        cls.transitions = {
            transition.attrib["ElementId"]: transition
            for transition in cls.model.findall("./StateMachine/Transition")
        }

    def test_project_documents_and_output_contract(self):
        project = xml_root(PROJECT_DIR / "metoo_gpif.cyfx")
        self.assertEqual(project.tag, "CyXmlSerializer")
        names = {
            element.attrib.get("name")
            for element in project.iter()
            if "persistent" in element.attrib
        }
        self.assertEqual(
            names,
            {"gpif2model.xml", "gpif2view.xml", "gpif2timingsimulation.xml",
             "metoo_gpif2config.h"},
        )
        self.assertTrue(MODEL_PATH.is_file())
        self.assertTrue(VIEW_PATH.is_file())
        self.assertTrue(TIMING_PATH.is_file())
        settings = {
            element.attrib["name"]: element.attrib["value"]
            for element in project.findall(".//Settings/Setting")
        }
        self.assertEqual(settings["GPIF2_OutputName"], "metoo_gpif2config")
        self.assertEqual(settings["GPIF2_OutputLocation"], ".")

    def test_interface_is_32_bit_synchronous_little_endian(self):
        setting = self.model.find(
            "./InterfaceDefination/InterfaceSetting"
        )
        self.assertIsNotNone(setting)
        expected = {
            "InterfaceType": "Slave",
            "CommunicationType": "Synchronous",
            "ClockSource": "External",
            "ClockEdge": "Positive",
            "Endianness": "LittleEndian",
            "DataBusWidth": "Bit32",
            "AddressBuswidth": "2",
        }
        for tag, value in expected.items():
            self.assertEqual(named(setting, tag), value)

    def test_four_thread_flags_and_control_pins(self):
        signals = signal_map(self.model)
        expected = {
            "METOO_CS_N": ("INPUT1", "GPIO_17", "Input", None),
            "METOO_WR_N": ("INPUT2", "GPIO_18", "Input", None),
            "METOO_OE_N": ("INPUT0", "GPIO_19", "Input", None),
            "METOO_RD_N": ("INPUT3", "GPIO_20", "Input", None),
            "METOO_CMD_READY_N": ("FLAG0", "GPIO_21", "Flags", "Thread_0_DMA_Ready"),
            "METOO_RSP_READY_N": ("FLAG1", "GPIO_22", "Flags", "Thread_1_DMA_Ready"),
            "METOO_PIPE_IN_READY_N": ("FLAG2", "GPIO_23", "Flags", "Thread_2_DMA_Ready"),
            "METOO_EOP_N": ("INPUT4", "GPIO_24", "Input", None),
            "METOO_PIPE_OUT_READY_N": ("FLAG3", "GPIO_25", "Flags", "Thread_3_DMA_Ready"),
        }
        self.assertEqual(len(signals), len(expected))
        by_name = {named(signal, "DisplayName"): signal for signal in signals.values()}
        self.assertEqual(set(by_name), set(expected))
        for display_name, (element_id, pin, signal_type, flag) in expected.items():
            signal = by_name[display_name]
            self.assertEqual(signal.attrib["ElementId"], element_id)
            self.assertEqual(signal.attrib["SignalType"], signal_type)
            self.assertEqual(named(signal, "GPIOPinNumber"), pin)
            self.assertEqual(named(signal, "Polarity"), "ActiveLow")
            self.assertEqual(signal.findtext("Flags"), flag)

    def test_states_have_expected_data_actions(self):
        expected_actions = {
            "IDLE": {"IN_ADDR"},
            "READ": {"DR_DATA", "IN_ADDR"},
            "WRITE": {"IN_DATA", "IN_ADDR"},
            "SHORT_PKT": {"COMMIT", "IN_DATA", "IN_ADDR"},
            "ZLP": {"COMMIT", "IN_ADDR"},
            "DSS_STATE": {"IN_ADDR"},
        }
        start_states = [
            state for state in self.states.values()
            if state.attrib["StateType"] == "StartState"
        ]
        self.assertEqual(len(start_states), 1)
        self.assertEqual(named(start_states[0], "DisplayName"), "RESET")
        self.assertEqual(len(self.states), 7)
        for display_name, action_types in expected_actions.items():
            state = next(
                state for state in self.states.values()
                if named(state, "DisplayName") == display_name
            )
            self.assertEqual(
                {action.attrib["ActionType"] for action in state.findall("Action")},
                action_types,
            )

    def test_idle_transitions_cover_full_short_and_zero_length_writes(self):
        by_source_dest = {
            (
                transition.attrib["SourceState"],
                transition.attrib["DestinationState"],
            ): transition.attrib["Equation"]
            for transition in self.transitions.values()
        }
        self.assertEqual(
            by_source_dest[("STARTSTATE1", "STATE1")], "LOGIC_ONE"
        )
        self.assertEqual(
            by_source_dest[("STATE1", "STATE2")],
            "METOO_WR_N&!METOO_CS_N&METOO_EOP_N&!METOO_RD_N&!METOO_OE_N",
        )
        self.assertEqual(
            by_source_dest[("STATE1", "STATE3")],
            "!METOO_WR_N&!METOO_CS_N&METOO_EOP_N&METOO_RD_N",
        )
        self.assertEqual(
            by_source_dest[("STATE1", "STATE4")],
            "!METOO_WR_N&!METOO_CS_N&!METOO_EOP_N&METOO_RD_N",
        )
        self.assertEqual(
            by_source_dest[("STATE1", "STATE5")],
            "METOO_WR_N&!METOO_CS_N&!METOO_EOP_N&METOO_RD_N",
        )

    def test_transition_graph_and_view_match_model(self):
        self.assertEqual(len(self.transitions), 16)
        for transition in self.transitions.values():
            self.assertIn(transition.attrib["SourceState"], self.states)
            self.assertIn(transition.attrib["DestinationState"], self.states)
        view_transitions = self.view.findall("./CyTransitions/CyTransition")
        self.assertEqual(len(view_transitions), len(self.transitions))
        for view_transition in view_transitions:
            transition = self.transitions[named(view_transition, "Name")]
            self.assertEqual(
                named(view_transition, "TransitionEquation"),
                transition.attrib["Equation"],
            )
            self.assertEqual(
                named(view_transition, "SourceName"),
                transition.attrib["SourceState"],
            )
            self.assertEqual(
                named(view_transition, "SinkName"),
                transition.attrib["DestinationState"],
            )

    def test_timing_scenarios_cover_all_threads(self):
        scenarios = self.timing.findall("Scenario")
        self.assertEqual(
            {scenario.attrib["CurrentThread"] for scenario in scenarios},
            {"Thread0", "Thread1", "Thread2", "Thread3"},
        )
        self.assertEqual(named(self.timing, "Clock"), "100")
        self.assertEqual(named(self.timing, "WaterMark"), "0")

    def test_no_reference_signal_names_remain(self):
        for path in (MODEL_PATH, VIEW_PATH):
            text = path.read_text(encoding="utf-8")
            for old_name in ("SLCS", "SLWR", "SLOE", "SLRD", "PKEND", "FLAGA", "FLAGB", "FLAGC", "FLAGD"):
                self.assertIsNone(
                    re.search(rf"\b{old_name}\b", text),
                    f"{old_name} remains in {path}",
                )

    def test_dma_socket_defaults_match_gpif_threads(self):
        source = (FX3_DIR / "src" / "metoo_fx3_dma_transport.c").read_text(
            encoding="utf-8"
        )
        for channel, socket in (
            ("command", "0"),
            ("response", "1"),
            ("pipe_in", "2"),
            ("pipe_out", "3"),
        ):
            self.assertIn(
                f"config.{channel}_socket = CY_U3P_PIB_SOCKET_{socket};",
                source,
            )
        self.assertEqual(24 // 4, 6)  # Command words on the 32-bit bus.
        self.assertEqual(16 // 4, 4)  # Response words on the 32-bit bus.


if __name__ == "__main__":
    unittest.main()
