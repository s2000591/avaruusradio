#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "UiTheme.h"

// -----------------------------------------------------------------------------
// FLOW-välilehti (M-34): staattinen signaalikaavio. Kuva on SVG-tekstinä tässä
// tiedostossa (ei erillisiä kuvatiedostoja eikä riippuvuuksia); JUCE piirtää sen
// Drawable-oliona. Värit: oranssi = ääni, sininen = modulaatio/ohjaus,
// katkoviiva = takaisinkytkentä ja hidas liike.
// Huom: JUCEn SVG-tuki on suppea (ei markereita) -> nuolenkärjet ovat polygoneja.
// -----------------------------------------------------------------------------
namespace FlowDiagramSvg
{
inline constexpr const char* svg = R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1240 540">
  <rect x="0" y="0" width="1240" height="540" rx="6" fill="#f4f1ea" stroke="#c9c3b6"/>

  <!-- ============ OSCILLATORS + FM CHAIN ============ -->
  <text x="30" y="34" font-size="13" font-family="sans-serif" font-weight="bold" fill="#1f1f1d">OSCILLATORS + FM CHAIN</text>
  <text x="250" y="34" font-size="11" font-family="sans-serif" fill="#6b675e">each oscillator pushes the next one's pitch (FM depth x Global FM)</text>

  <rect x="30"  y="50" width="80" height="44" rx="5" fill="#ffffff" stroke="#c8641b" stroke-width="1.5"/>
  <rect x="130" y="50" width="80" height="44" rx="5" fill="#ffffff" stroke="#c8641b" stroke-width="1.5"/>
  <rect x="230" y="50" width="80" height="44" rx="5" fill="#ffffff" stroke="#c8641b" stroke-width="1.5"/>
  <rect x="330" y="50" width="80" height="44" rx="5" fill="#ffffff" stroke="#c8641b" stroke-width="1.5"/>
  <rect x="430" y="50" width="80" height="44" rx="5" fill="#ffffff" stroke="#c8641b" stroke-width="1.5"/>
  <rect x="530" y="50" width="80" height="44" rx="5" fill="#ffffff" stroke="#c8641b" stroke-width="2.5"/>
  <text x="70"  y="77" font-size="13" font-family="sans-serif" text-anchor="middle" fill="#1f1f1d">OSC 1</text>
  <text x="170" y="77" font-size="13" font-family="sans-serif" text-anchor="middle" fill="#1f1f1d">OSC 2</text>
  <text x="270" y="77" font-size="13" font-family="sans-serif" text-anchor="middle" fill="#1f1f1d">OSC 3</text>
  <text x="370" y="77" font-size="13" font-family="sans-serif" text-anchor="middle" fill="#1f1f1d">OSC 4</text>
  <text x="470" y="77" font-size="13" font-family="sans-serif" text-anchor="middle" fill="#1f1f1d">OSC 5</text>
  <text x="570" y="77" font-size="13" font-family="sans-serif" text-anchor="middle" fill="#1f1f1d">OSC 6</text>
  <text x="570" y="110" font-size="10" font-family="sans-serif" text-anchor="middle" fill="#6b675e">main voice</text>

  <!-- FM-nuolet 1>2 ... 5>6 -->
  <line x1="110" y1="72" x2="124" y2="72" stroke="#3a7ca5" stroke-width="2"/><polygon points="130,72 122,67 122,77" fill="#3a7ca5"/>
  <line x1="210" y1="72" x2="224" y2="72" stroke="#3a7ca5" stroke-width="2"/><polygon points="230,72 222,67 222,77" fill="#3a7ca5"/>
  <line x1="310" y1="72" x2="324" y2="72" stroke="#3a7ca5" stroke-width="2"/><polygon points="330,72 322,67 322,77" fill="#3a7ca5"/>
  <line x1="410" y1="72" x2="424" y2="72" stroke="#3a7ca5" stroke-width="2"/><polygon points="430,72 422,67 422,77" fill="#3a7ca5"/>
  <line x1="510" y1="72" x2="524" y2="72" stroke="#3a7ca5" stroke-width="2"/><polygon points="530,72 522,67 522,77" fill="#3a7ca5"/>

  <!-- Oskillaattorien kisko alas (Tap, portit, rekisteri) -->
  <line x1="70"  y1="94" x2="70"  y2="130" stroke="#c8641b" stroke-width="1.2"/>
  <line x1="170" y1="94" x2="170" y2="130" stroke="#c8641b" stroke-width="1.2"/>
  <line x1="270" y1="94" x2="270" y2="130" stroke="#c8641b" stroke-width="1.2"/>
  <line x1="370" y1="94" x2="370" y2="130" stroke="#c8641b" stroke-width="1.2"/>
  <line x1="470" y1="94" x2="470" y2="130" stroke="#c8641b" stroke-width="1.2"/>
  <line x1="570" y1="118" x2="570" y2="130" stroke="#c8641b" stroke-width="1.2"/>
  <line x1="70" y1="130" x2="570" y2="130" stroke="#c8641b" stroke-width="1.2"/>

  <!-- ============ TAP ============ -->
  <line x1="320" y1="130" x2="320" y2="160" stroke="#c8641b" stroke-width="2"/><polygon points="320,166 315,158 325,158" fill="#c8641b"/>
  <rect x="230" y="166" width="180" height="50" rx="5" fill="#ffffff" stroke="#c8641b" stroke-width="1.5"/>
  <text x="320" y="186" font-size="13" font-family="sans-serif" text-anchor="middle" font-weight="bold" fill="#1f1f1d">TAP</text>
  <text x="320" y="204" font-size="10" font-family="sans-serif" text-anchor="middle" fill="#4a4740">listen point: OSC 1-6 or ALL</text>

  <!-- ============ LOGIC ============ -->
  <line x1="105" y1="130" x2="105" y2="260" stroke="#3a7ca5" stroke-width="1.2" stroke-dasharray="3,3"/>
  <line x1="505" y1="130" x2="505" y2="260" stroke="#3a7ca5" stroke-width="1.2" stroke-dasharray="3,3"/>
  <line x1="190" y1="130" x2="190" y2="160" stroke="#3a7ca5" stroke-width="1.2" stroke-dasharray="3,3"/>
  <line x1="190" y1="160" x2="190" y2="260" stroke="#3a7ca5" stroke-width="1.2" stroke-dasharray="3,3"/>
  <text x="112" y="236" font-size="10" font-family="sans-serif" fill="#6b675e">sign (&gt;0 = 1)</text>

  <rect x="30"  y="266" width="150" height="54" rx="5" fill="#ffffff" stroke="#c8641b" stroke-width="1.5"/>
  <text x="105" y="287" font-size="13" font-family="sans-serif" text-anchor="middle" font-weight="bold" fill="#1f1f1d">GATE A</text>
  <text x="105" y="306" font-size="10" font-family="sans-serif" text-anchor="middle" fill="#4a4740">XOR / AND / OR ... of 2 osc</text>
  <rect x="200" y="266" width="150" height="54" rx="5" fill="#ffffff" stroke="#c8641b" stroke-width="1.5"/>
  <text x="275" y="287" font-size="13" font-family="sans-serif" text-anchor="middle" font-weight="bold" fill="#1f1f1d">GATE B</text>
  <text x="275" y="306" font-size="10" font-family="sans-serif" text-anchor="middle" fill="#4a4740">XOR / AND / OR ... of 2 osc</text>
  <line x1="275" y1="245" x2="275" y2="260" stroke="#3a7ca5" stroke-width="1.2" stroke-dasharray="3,3"/>
  <line x1="190" y1="245" x2="275" y2="245" stroke="#3a7ca5" stroke-width="1.2" stroke-dasharray="3,3"/>

  <rect x="400" y="266" width="130" height="54" rx="5" fill="#ffffff" stroke="#c8641b" stroke-width="1.5"/>
  <text x="465" y="287" font-size="13" font-family="sans-serif" text-anchor="middle" font-weight="bold" fill="#1f1f1d">REGISTER</text>
  <text x="465" y="306" font-size="10" font-family="sans-serif" text-anchor="middle" fill="#4a4740">8 bits, Clock + Data osc</text>
  <line x1="530" y1="293" x2="544" y2="293" stroke="#c8641b" stroke-width="2"/><polygon points="550,293 542,288 542,298" fill="#c8641b"/>
  <rect x="550" y="266" width="70" height="54" rx="5" fill="#ffffff" stroke="#c8641b" stroke-width="1.5"/>
  <text x="585" y="291" font-size="13" font-family="sans-serif" text-anchor="middle" font-weight="bold" fill="#1f1f1d">DAC</text>
  <text x="585" y="308" font-size="10" font-family="sans-serif" text-anchor="middle" fill="#4a4740">bits &gt; steps</text>

  <!-- ============ MIX ============ -->
  <line x1="410" y1="191" x2="700" y2="191" stroke="#c8641b" stroke-width="2"/>
  <line x1="700" y1="191" x2="700" y2="268" stroke="#c8641b" stroke-width="2"/>
  <text x="600" y="185" font-size="10" font-family="sans-serif" fill="#6b675e">Osc level</text>
  <line x1="105" y1="320" x2="105" y2="345" stroke="#c8641b" stroke-width="2"/>
  <line x1="275" y1="320" x2="275" y2="345" stroke="#c8641b" stroke-width="2"/>
  <line x1="105" y1="345" x2="690" y2="345" stroke="#c8641b" stroke-width="2"/>
  <line x1="690" y1="345" x2="690" y2="300" stroke="#c8641b" stroke-width="2"/>
  <text x="300" y="360" font-size="10" font-family="sans-serif" fill="#6b675e">Logic level</text>
  <line x1="620" y1="293" x2="672" y2="293" stroke="#c8641b" stroke-width="2"/>
  <text x="628" y="286" font-size="10" font-family="sans-serif" fill="#6b675e">DAC level</text>
  <circle cx="696" cy="293" r="22" fill="#ffffff" stroke="#c8641b" stroke-width="2"/>
  <text x="696" y="299" font-size="18" font-family="sans-serif" text-anchor="middle" fill="#1f1f1d">+</text>

  <!-- ============ OUTPUT CHAIN ============ -->
  <line x1="718" y1="293" x2="744" y2="293" stroke="#c8641b" stroke-width="2.5"/><polygon points="750,293 742,288 742,298" fill="#c8641b"/>
  <rect x="750" y="263" width="110" height="60" rx="5" fill="#ffffff" stroke="#c8641b" stroke-width="1.5"/>
  <text x="805" y="286" font-size="13" font-family="sans-serif" text-anchor="middle" font-weight="bold" fill="#1f1f1d">TUNER</text>
  <text x="805" y="304" font-size="10" font-family="sans-serif" text-anchor="middle" fill="#4a4740">filter LP &gt; BP &gt; HP</text>

  <line x1="860" y1="293" x2="874" y2="293" stroke="#c8641b" stroke-width="2.5"/><polygon points="880,293 872,288 872,298" fill="#c8641b"/>
  <rect x="880" y="263" width="80" height="60" rx="5" fill="#ffffff" stroke="#c8641b" stroke-width="1.5"/>
  <text x="920" y="298" font-size="13" font-family="sans-serif" text-anchor="middle" font-weight="bold" fill="#1f1f1d">VOLUME</text>

  <line x1="960" y1="293" x2="974" y2="293" stroke="#c8641b" stroke-width="2.5"/><polygon points="980,293 972,288 972,298" fill="#c8641b"/>
  <rect x="980" y="263" width="100" height="60" rx="5" fill="#ffffff" stroke="#c8641b" stroke-width="1.5"/>
  <text x="1030" y="286" font-size="13" font-family="sans-serif" text-anchor="middle" font-weight="bold" fill="#1f1f1d">MIDI GATE</text>
  <text x="1030" y="304" font-size="10" font-family="sans-serif" text-anchor="middle" fill="#4a4740">a note opens it</text>

  <line x1="1080" y1="293" x2="1094" y2="293" stroke="#c8641b" stroke-width="2.5"/><polygon points="1100,293 1092,288 1092,298" fill="#c8641b"/>
  <rect x="1100" y="263" width="90" height="60" rx="5" fill="#ffffff" stroke="#1f1f1d" stroke-width="1.5"/>
  <text x="1145" y="286" font-size="13" font-family="sans-serif" text-anchor="middle" font-weight="bold" fill="#1f1f1d">SAFETY</text>
  <text x="1145" y="304" font-size="10" font-family="sans-serif" text-anchor="middle" fill="#4a4740">limit -1 dBFS</text>

  <line x1="1190" y1="293" x2="1218" y2="293" stroke="#c8641b" stroke-width="2.5"/><polygon points="1226,293 1216,287 1216,299" fill="#c8641b"/>
  <text x="1210" y="320" font-size="11" font-family="sans-serif" text-anchor="middle" font-weight="bold" fill="#1f1f1d">OUT</text>

  <!-- MIDI-nuotit -->
  <rect x="980" y="160" width="100" height="44" rx="5" fill="#ffffff" stroke="#3a7ca5" stroke-width="1.5"/>
  <text x="1030" y="187" font-size="12" font-family="sans-serif" text-anchor="middle" fill="#1f1f1d">MIDI notes</text>
  <line x1="1030" y1="204" x2="1030" y2="256" stroke="#3a7ca5" stroke-width="1.5"/><polygon points="1030,262 1025,254 1035,254" fill="#3a7ca5"/>

  <!-- ============ FEEDBACK A / B ============ -->
  <rect x="200" y="405" width="400" height="60" rx="5" fill="#ffffff" stroke="#3a7ca5" stroke-width="1.5" stroke-dasharray="6,3"/>
  <text x="400" y="428" font-size="13" font-family="sans-serif" text-anchor="middle" font-weight="bold" fill="#1f1f1d">FEEDBACK A / B</text>
  <text x="400" y="447" font-size="10" font-family="sans-serif" text-anchor="middle" fill="#4a4740">scan a source (OSC, GATE A/B, DAC) and send it back into the oscillators' FM</text>
  <line x1="465" y1="320" x2="465" y2="398" stroke="#3a7ca5" stroke-width="1.2" stroke-dasharray="4,3"/><polygon points="465,404 460,396 470,396" fill="#3a7ca5"/>
  <line x1="240" y1="345" x2="240" y2="398" stroke="#3a7ca5" stroke-width="1.2" stroke-dasharray="4,3"/><polygon points="240,404 235,396 245,396" fill="#3a7ca5"/>
  <!-- takaisin oskillaattoreille -->
  <line x1="200" y1="435" x2="14" y2="435" stroke="#3a7ca5" stroke-width="2" stroke-dasharray="6,3"/>
  <line x1="14" y1="435" x2="14" y2="72" stroke="#3a7ca5" stroke-width="2" stroke-dasharray="6,3"/>
  <line x1="14" y1="72" x2="24" y2="72" stroke="#3a7ca5" stroke-width="2"/><polygon points="30,72 22,67 22,77" fill="#3a7ca5"/>
  <text x="22" y="490" font-size="10" font-family="sans-serif" fill="#6b675e">back into the FM inputs: this is where the real chaos starts</text>

  <!-- ============ DRIFT ============ -->
  <rect x="700" y="40" width="210" height="60" rx="5" fill="#ffffff" stroke="#3a7ca5" stroke-width="1.5"/>
  <text x="805" y="63" font-size="13" font-family="sans-serif" text-anchor="middle" font-weight="bold" fill="#1f1f1d">DRIFT</text>
  <text x="805" y="82" font-size="10" font-family="sans-serif" text-anchor="middle" fill="#4a4740">slow chaotic orbit (1-15 s)</text>
  <line x1="700" y1="70" x2="616" y2="70" stroke="#3a7ca5" stroke-width="1.5" stroke-dasharray="4,3"/><polygon points="612,70 620,65 620,75" fill="#3a7ca5"/>
  <text x="640" y="62" font-size="10" font-family="sans-serif" fill="#6b675e">tuning</text>
  <line x1="770" y1="100" x2="770" y2="256" stroke="#3a7ca5" stroke-width="1.5" stroke-dasharray="4,3"/><polygon points="770,262 765,254 775,254" fill="#3a7ca5"/>
  <text x="777" y="215" font-size="10" font-family="sans-serif" fill="#6b675e">Tuner freq</text>
  <line x1="910" y1="70" x2="1210" y2="70" stroke="#3a7ca5" stroke-width="1.5" stroke-dasharray="4,3"/>
  <line x1="1210" y1="70" x2="1210" y2="230" stroke="#3a7ca5" stroke-width="1.5" stroke-dasharray="4,3"/>
  <line x1="1210" y1="370" x2="1210" y2="435" stroke="#3a7ca5" stroke-width="1.5" stroke-dasharray="4,3"/>
  <line x1="1210" y1="435" x2="606" y2="435" stroke="#3a7ca5" stroke-width="1.5" stroke-dasharray="4,3"/><polygon points="600,435 608,430 608,440" fill="#3a7ca5"/>
  <text x="900" y="428" font-size="10" font-family="sans-serif" fill="#6b675e">moves the feedback scan knobs</text>

  <!-- ============ GLOBAL FM ============ -->
  <rect x="795" y="115" width="170" height="44" rx="5" fill="#ffffff" stroke="#3a7ca5" stroke-width="1.5"/>
  <text x="880" y="134" font-size="12" font-family="sans-serif" text-anchor="middle" font-weight="bold" fill="#1f1f1d">GLOBAL FM (Chaos)</text>
  <text x="880" y="150" font-size="10" font-family="sans-serif" text-anchor="middle" fill="#4a4740">scales all FM and feedback</text>

  <!-- ============ LEGEND ============ -->
  <line x1="700" y1="490" x2="740" y2="490" stroke="#c8641b" stroke-width="2.5"/>
  <text x="748" y="494" font-size="11" font-family="sans-serif" fill="#4a4740">sound</text>
  <line x1="810" y1="490" x2="850" y2="490" stroke="#3a7ca5" stroke-width="2"/>
  <text x="858" y="494" font-size="11" font-family="sans-serif" fill="#4a4740">modulation / control</text>
  <line x1="1000" y1="490" x2="1040" y2="490" stroke="#3a7ca5" stroke-width="2" stroke-dasharray="6,3"/>
  <text x="1048" y="494" font-size="11" font-family="sans-serif" fill="#4a4740">feedback / slow movement</text>
  <text x="700" y="520" font-size="10" font-family="sans-serif" fill="#6b675e">Dimmed panels on the MAIN page = not heard right now. Hover any control for a tip.</text>
</svg>)svg";
}

class FlowDiagram final : public juce::Component
{
public:
    FlowDiagram()
    {
        drawable = juce::Drawable::createFromImageData (FlowDiagramSvg::svg, std::strlen (FlowDiagramSvg::svg));
    }

    void paint (juce::Graphics& g) override
    {
        if (drawable != nullptr)
            drawable->drawWithin (g, getLocalBounds().toFloat(), juce::RectanglePlacement::centred, 1.0f);
    }

private:
    std::unique_ptr<juce::Drawable> drawable;
};
