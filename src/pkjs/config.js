module.exports = [
  {
    type: "heading",
    defaultValue: "Configuration",
  },
  {
    type: "section",
    items: [
      {
        type: "heading",
        defaultValue: "General",
      },
      {
        type: "toggle",
        messageKey: "HOURLY_CHIME",
        label: "Enable Hourly Chime",
        defaultValue: true
      },
      {
        type: "radiogroup",
        messageKey: "XCLOCK_MODE",
        label: "xclock Display Mode",
        options: [
          {
            "label": "Both",
            "value": "0"
          },
          {
            "label": "Digital",
            "value": "1"
          },
          {
            "label": "Analog",
            "value": "2"
          }
        ],
        defaultValue: "0"
      },
      {
        type: "radiogroup",
        messageKey: "PBLVIEW_MODE",
        label: "pblview Display Metric",
        options: [
          {
            "label": "Random (RNG)",
            "value": "0"
          },
          {
            "label": "Heart Rate (BPM)",
            "value": "1"
          }
        ],
        defaultValue: "0"
      }
    ],
  },
  {
    type: "section",
    items: [
      {
        type: "heading",
        defaultValue: "Colors",
      },
      {
        type: "color",
        messageKey: "BG_COLOR",
        defaultValue: "00AAFF",
        label: "Background Color"
      },
      {
        type: "color",
        messageKey: "CLOCK_HANDS_COLOR",
        defaultValue: "00AAFF",
        label: "xclock Hands Color"
      }
    ]
  },
  {
    type: "submit",
    defaultValue: "Save Settings",
  },
];
